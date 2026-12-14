/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "software/Encoder.hpp"
#include "utility/Logger.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
  struct PolarConfig
  {
    static constexpr int HEIGHT = 64;
    static constexpr int WIDTH = 512;
    static constexpr double IRIS_COVERAGE = 0.9;
    static constexpr double ANTI_ALIAS = 0.5;
    static constexpr double RADIAL_SIGMA = 2.0;
  };

  struct MaskConfig
  {
    static constexpr int MORPH_SIZE = 15;
    static constexpr double CONTRAST = 60.0;
    static constexpr int DILATE_SIZE = 7;
    static constexpr float THRESHOLD = 3.0f;
    static constexpr size_t MIN_REFERENCE = 16;
    static constexpr float MAD_TO_SIGMA = 1.4826f;
  };

  struct FilterConfig
  {
    static constexpr float FREQUENCY = 0.07f;
    static constexpr float BANDWIDTH = 0.55f;
  };

  struct EncoderConfig
  {
    static constexpr int HEIGHT = 8;
    static constexpr int WIDTH = 128;
    static constexpr double FRAGILE_BITS = 0.2;
  };

  float median(std::vector<float> values)
  {
    std::sort(values.begin(), values.end());
    float value = values[values.size() / 2];
    if (values.size() % 2 == 0)
      value = (value + values[values.size() / 2 - 1]) * 0.5f;
    return value;
  }

  bool isInformation(int col)
  {
    constexpr int octant = PolarConfig::WIDTH / 8;
    return col < octant || col >= PolarConfig::WIDTH - octant ||
      (col >= PolarConfig::WIDTH / 2 - octant &&
       col < PolarConfig::WIDTH / 2 + octant);
  }
} // namespace

namespace software
{
  types::Status Encoder::encode(
    const types::Frame& frame, const types::EyeFeatures& features,
    types::EyeCode& code
  )
  {
    cv::Mat input = frame.mat();
    if (input.empty())
      return logger::Warning("Encoder: Input frame is empty");

    input.convertTo(input, CV_32F, 1.0 / 256.0);

    cv::Mat valid;
    const cv::Mat normalized = normalize(input, features, valid);
    mask(normalized, valid);
    const cv::Mat enhanced = enhance(normalized);
    const cv::Mat filtered = logGabor(enhanced);
    code = encode(filtered, valid);

    return types::Status::SUCCESS;
  }

  cv::Mat Encoder::normalize(
    const cv::Mat& image, const types::EyeFeatures& features, cv::Mat& valid
  )
  {
    const float diff = features.iris.r - features.pupil.r;
    const double step = std::max(
      2.0 * CV_PI * features.iris.r / PolarConfig::WIDTH,
      diff * PolarConfig::IRIS_COVERAGE / PolarConfig::HEIGHT
    );
    cv::Mat source;
    cv::GaussianBlur(image, source, cv::Size(), PolarConfig::ANTI_ALIAS * step);

    cv::Mat mapX(PolarConfig::HEIGHT, PolarConfig::WIDTH, CV_32F);
    cv::Mat mapY(PolarConfig::HEIGHT, PolarConfig::WIDTH, CV_32F);
    valid = cv::Mat(PolarConfig::HEIGHT, PolarConfig::WIDTH, CV_8UC1, cv::Scalar(0));
    for (int col = 0; col < PolarConfig::WIDTH; ++col)
    {
      const double theta =
        2.0 * CV_PI * static_cast<double>(col) / PolarConfig::WIDTH;
      const double cos = std::cos(theta);
      const double sin = std::sin(theta);

      const double pupilX = features.pupil.x + features.pupil.r * cos;
      const double pupilY = features.pupil.y + features.pupil.r * sin;

      const double irisX = features.iris.x + features.iris.r * cos;
      const double irisY = features.iris.y + features.iris.r * sin;

      for (int row = 0; row < PolarConfig::HEIGHT; ++row)
      {
        const double t = PolarConfig::IRIS_COVERAGE *
          (static_cast<double>(row) + 0.5) / PolarConfig::HEIGHT;
        const float x = static_cast<float>(pupilX + t * (irisX - pupilX));
        const float y = static_cast<float>(pupilY + t * (irisY - pupilY));
        mapX.at<float>(row, col) = x;
        mapY.at<float>(row, col) = y;

        if (x >= 0.0f && x <= image.cols - 1 && y >= 0.0f && y <= image.rows - 1)
          valid.at<uchar>(row, col) = 255;
      }
    }

    cv::Mat normalized;
    cv::remap(
      source, normalized, mapX, mapY, cv::INTER_LINEAR, cv::BORDER_CONSTANT,
      cv::Scalar(0)
    );
    return normalized;
  }

  void Encoder::mask(const cv::Mat& image, cv::Mat& mask)
  {
    cv::Mat image8;
    image.convertTo(image8, CV_8U);

    cv::Mat reflection;
    cv::morphologyEx(
      image8, reflection, cv::MORPH_TOPHAT,
      cv::getStructuringElement(
        cv::MORPH_ELLIPSE, cv::Size(MaskConfig::MORPH_SIZE, MaskConfig::MORPH_SIZE)
      )
    );
    cv::threshold(
      reflection, reflection, MaskConfig::CONTRAST, 255, cv::THRESH_BINARY
    );
    cv::dilate(
      reflection, reflection,
      cv::getStructuringElement(
        cv::MORPH_ELLIPSE, cv::Size(MaskConfig::DILATE_SIZE, MaskConfig::DILATE_SIZE)
      )
    );
    mask.setTo(cv::Scalar(0), reflection);

    std::vector<float> reference;
    std::vector<float> deviations;
    for (int row = 0; row < PolarConfig::HEIGHT; ++row)
    {
      const float* values = image.ptr<float>(row);
      uchar* masked = mask.ptr<uchar>(row);

      reference.clear();
      for (int col = 0; col < PolarConfig::WIDTH; ++col)
      {
        if (isInformation(col) && masked[col] != 0)
          reference.push_back(values[col]);
      }

      if (reference.size() >= MaskConfig::MIN_REFERENCE)
      {
        const float center = median(reference);
        deviations.clear();
        for (const float value : reference)
          deviations.push_back(std::abs(value - center));

        const float sigma = median(deviations) * MaskConfig::MAD_TO_SIGMA;
        const float limit = MaskConfig::THRESHOLD * std::max(sigma, 1e-3f);

        for (int col = 0; col < PolarConfig::WIDTH; ++col)
        {
          if (!isInformation(col) && std::abs(values[col] - center) > limit)
            masked[col] = 0;
        }
      }
    }
  }

  cv::Mat Encoder::enhance(const cv::Mat& image)
  {
    const int size =
      2 * static_cast<int>(std::ceil(3.0 * PolarConfig::RADIAL_SIGMA)) + 1;

    cv::Mat enhanced;
    cv::GaussianBlur(
      image, enhanced, cv::Size(1, size), 0.0, PolarConfig::RADIAL_SIGMA
    );
    return enhanced;
  }

  cv::Mat Encoder::logGabor(const cv::Mat& image)
  {
    cv::Mat spectrum;
    cv::dft(image, spectrum, cv::DFT_ROWS | cv::DFT_COMPLEX_OUTPUT);

    const int half = image.cols / 2;
    cv::Mat filter(1, image.cols, CV_32F, cv::Scalar(0));
    for (int x = 1; x < half; ++x)
    {
      const float f = static_cast<float>(x) / static_cast<float>(half);
      filter.at<float>(0, x) = std::exp(
        -0.5f *
        std::pow(
          std::log(f / FilterConfig::FREQUENCY) / std::log(FilterConfig::BANDWIDTH),
          2.0f
        )
      );
    }

    cv::Mat filterRows;
    cv::repeat(filter, image.rows, 1, filterRows);

    std::vector<cv::Mat> channels;
    cv::split(spectrum, channels);
    channels[0] = channels[0].mul(filterRows);
    channels[1] = channels[1].mul(filterRows);
    cv::merge(channels, spectrum);

    cv::Mat filtered;
    cv::dft(
      spectrum, filtered,
      cv::DFT_INVERSE | cv::DFT_SCALE | cv::DFT_ROWS | cv::DFT_COMPLEX_OUTPUT
    );
    return filtered;
  }

  types::EyeCode Encoder::encode(const cv::Mat& image, const cv::Mat& maskImage)
  {
    cv::Mat averaged;
    cv::blur(image, averaged, cv::Size(3, 3));

    std::vector<std::pair<cv::Vec2f, bool>> samples;
    std::vector<float> real;
    std::vector<float> imaginary;
    for (int row = 0; row < EncoderConfig::HEIGHT; ++row)
    {
      for (int col = 0; col < EncoderConfig::WIDTH; ++col)
      {
        const int y = row * PolarConfig::HEIGHT / EncoderConfig::HEIGHT +
          PolarConfig::HEIGHT / (2 * EncoderConfig::HEIGHT);
        const int x = col * PolarConfig::WIDTH / EncoderConfig::WIDTH;

        const cv::Vec2f value = averaged.at<cv::Vec2f>(y, x);
        const bool valid = maskImage.at<uchar>(y, x) != 0;
        samples.emplace_back(value, valid);
        if (valid)
        {
          real.push_back(std::abs(value[0]));
          imaginary.push_back(std::abs(value[1]));
        }
      }
    }

    auto threshold = [](std::vector<float>& magnitudes)
    {
      if (magnitudes.empty())
        return 0.0f;

      const auto index = static_cast<size_t>(
        EncoderConfig::FRAGILE_BITS * static_cast<double>(magnitudes.size() - 1)
      );
      std::nth_element(
        magnitudes.begin(), magnitudes.begin() + index, magnitudes.end()
      );
      return magnitudes[index];
    };
    const float realThreshold = threshold(real);
    const float imaginaryThreshold = threshold(imaginary);

    types::EyeCode code;
    size_t bitIndex = 0;
    for (const auto& sample : samples)
    {
      code.data[bitIndex] = sample.first[0] > 0.0f;
      code.mask[bitIndex++] =
        sample.second && std::abs(sample.first[0]) >= realThreshold;

      code.data[bitIndex] = sample.first[1] > 0.0f;
      code.mask[bitIndex++] =
        sample.second && std::abs(sample.first[1]) >= imaginaryThreshold;
    }
    return code;
  }
} // namespace software
