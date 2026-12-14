/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "software/Detector.hpp"
#include "utility/Logger.hpp"

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace
{
  struct PupilConfig
  {
    static constexpr int BLUR_SIZE = 9;
    static constexpr double THRESHOLD = 29.0;
    static constexpr int MORPH_SIZE = 11;
    static constexpr double AREA = 200.0;
    static constexpr double MIN_RATIO = 0.5;
    static constexpr double MAX_RATIO = 2.0;
    static constexpr double CIRCULARITY = 0.6;
    static constexpr double SCORE = 20000.0;
  };

  struct IrisConfig
  {
    static constexpr float PUPIL_RADIUS = 32.0f;
    static constexpr double BLUR_SIGMA = 2.0;
    static constexpr int ANGLE = 40;
    static constexpr float MIN_SCALE = 1.8f;
    static constexpr float MAX_SCALE = 7.0f;
    static constexpr float EDGE_WIDTH = 0.1f;
    static constexpr float CENTER_SEARCH = 0.4f;
    static constexpr float VALID_FRACTION = 0.25f;
    static constexpr float SCORE = 256.0f;
  };

  struct ReflectionConfig
  {
    static constexpr int MORPH_SIZE = 15;
    static constexpr double CONTRAST = 60.0;
    static constexpr int DILATE_SIZE = 7;
  };

  struct IrisCandidate
  {
    float score = -std::numeric_limits<float>::infinity();
    types::Circle iris;
  };

  IrisCandidate findCandidate(
    const cv::Mat& image, const cv::Mat& reflections, const cv::Point2f& center,
    const std::vector<cv::Point2f>& directions, float start, int count, int edge
  )
  {
    const int minValid = static_cast<int>(
      IrisConfig::VALID_FRACTION * static_cast<float>(directions.size())
    );

    std::vector<float> intensities(
      static_cast<size_t>(count), std::numeric_limits<float>::quiet_NaN()
    );
    for (int i = 0; i < count; ++i)
    {
      const float r = start + static_cast<float>(i);
      float sum = 0.0f;
      int count = 0;
      for (const auto& direction : directions)
      {
        const float x = center.x + r * direction.x;
        const float y = center.y + r * direction.y;
        const int x0 = static_cast<int>(std::floor(x));
        const int y0 = static_cast<int>(std::floor(y));

        bool valid = x0 >= 0 && y0 >= 0 && x0 < image.cols - 1 &&
          y0 < image.rows - 1 && reflections.at<uchar>(cvRound(y), cvRound(x)) == 0;
        if (valid)
        {
          const float fx = x - static_cast<float>(x0);
          const float fy = y - static_cast<float>(y0);
          const float* row0 = image.ptr<float>(y0);
          const float* row1 = image.ptr<float>(y0 + 1);
          sum += row0[x0] * (1.0f - fx) * (1.0f - fy) +
            row0[x0 + 1] * fx * (1.0f - fy) + row1[x0] * (1.0f - fx) * fy +
            row1[x0 + 1] * fx * fy;
          ++count;
        }
      }

      if (count >= minValid)
        intensities[i] = sum / static_cast<float>(count);
    }

    IrisCandidate best{.iris = {.x = center.x, .y = center.y}};
    for (int i = 0; i + 2 * edge < count; ++i)
    {
      if (!std::isnan(intensities[i]) && !std::isnan(intensities[i + 2 * edge]))
      {
        const float difference = intensities[i + 2 * edge] - intensities[i];
        if (difference > best.score)
        {
          best.score = difference;
          best.iris.r = start + static_cast<float>(i + edge);
        }
      }
    }
    return best;
  }
} // namespace

namespace software
{
  types::Status Detector::find(
    const types::Frame& frame, types::EyeFeatures& features
  )
  {
    cv::Mat input = frame.mat();
    if (input.empty())
      return logger::Warning("Detector: Input frame is empty");

    features.pupil = findPupil(input);
    if (features.pupil.r == 0)
      return types::Status::FAIL;

    features.iris = findIris(input, features.pupil);
    if (features.iris.r == 0)
      return types::Status::FAIL;

    return logger::Info("Detector: Successfully found eye features.");
  }

  types::Circle Detector::findPupil(const cv::Mat& input)
  {
    cv::Mat image;
    input.convertTo(image, CV_8UC1, 1.0 / 256.0);

    const cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE();
    clahe->setClipLimit(2.0);
    clahe->apply(image, image);

    cv::GaussianBlur(
      image, image, cv::Size(PupilConfig::BLUR_SIZE, PupilConfig::BLUR_SIZE), 0
    );
    cv::threshold(image, image, PupilConfig::THRESHOLD, 255, cv::THRESH_BINARY_INV);
    cv::morphologyEx(
      image, image, cv::MORPH_CLOSE,
      cv::getStructuringElement(
        cv::MORPH_ELLIPSE, cv::Size(PupilConfig::MORPH_SIZE, PupilConfig::MORPH_SIZE)
      )
    );

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(image, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    if (contours.empty())
    {
      logger::Warning("Detector: No contours found.");
      return types::Circle();
    }

    double bestScore = -1.0;
    size_t bestIndex = SIZE_MAX;
    for (size_t i = 0; i < contours.size(); ++i)
    {
      const double area = cv::contourArea(contours[i]);
      const cv::Rect rect = cv::boundingRect(contours[i]);
      if (area < PupilConfig::AREA || rect.x <= 1 || rect.y <= 1 ||
          rect.br().x >= input.cols - 1 || rect.br().y >= input.rows - 1)
        continue;

      const float aspect =
        static_cast<float>(rect.width) / static_cast<float>(rect.height);
      if (aspect < PupilConfig::MIN_RATIO || aspect > PupilConfig::MAX_RATIO)
        continue;

      const double perimeter = cv::arcLength(contours[i], true);
      const double circularity = 4.0 * CV_PI * area / (perimeter * perimeter);
      if (circularity < PupilConfig::CIRCULARITY)
        continue;

      const double score = area * std::pow(circularity, 2.0);
      if (score > bestScore)
      {
        bestScore = score;
        bestIndex = i;
      }
    }

    if (bestScore < PupilConfig::SCORE)
    {
      logger::Warning("Detector: No suitable contour found.");
      return types::Circle();
    }

    const cv::RotatedRect ellipse = cv::fitEllipse(contours[bestIndex]);
    return types::Circle{
      ellipse.center.x, ellipse.center.y,
      (ellipse.size.width + ellipse.size.height) * 0.25f
    };
  }

  types::Circle Detector::findIris(const cv::Mat& input, const types::Circle& pupil)
  {
    cv::Mat image;
    const double scale = IrisConfig::PUPIL_RADIUS / pupil.r;
    cv::resize(input, image, cv::Size(), scale, scale, cv::INTER_AREA);

    cv::Mat reflections;
    image.convertTo(reflections, CV_8UC1, 1.0 / 256.0);

    cv::morphologyEx(
      reflections, reflections, cv::MORPH_TOPHAT,
      cv::getStructuringElement(
        cv::MORPH_ELLIPSE,
        cv::Size(ReflectionConfig::MORPH_SIZE, ReflectionConfig::MORPH_SIZE)
      )
    );
    cv::threshold(
      reflections, reflections, ReflectionConfig::CONTRAST, 255, cv::THRESH_BINARY
    );
    cv::dilate(
      reflections, reflections,
      cv::getStructuringElement(
        cv::MORPH_ELLIPSE,
        cv::Size(ReflectionConfig::DILATE_SIZE, ReflectionConfig::DILATE_SIZE)
      )
    );

    image.convertTo(image, CV_32F);
    cv::GaussianBlur(image, image, cv::Size(), IrisConfig::BLUR_SIGMA);

    std::vector<cv::Point2f> directions;
    for (int angle = -IrisConfig::ANGLE; angle < IrisConfig::ANGLE; ++angle)
    {
      for (const int offset : {0, 180})
      {
        const double rad = (angle + offset) * CV_PI / 180.0;
        directions.emplace_back(
          static_cast<float>(std::cos(rad)), static_cast<float>(std::sin(rad))
        );
      }
    }

    const float start = IrisConfig::MIN_SCALE * IrisConfig::PUPIL_RADIUS;
    const float end = IrisConfig::MAX_SCALE * IrisConfig::PUPIL_RADIUS;
    const int count = static_cast<int>(std::ceil(end - start));
    const int edge = std::max(
      1,
      static_cast<int>(std::round(IrisConfig::EDGE_WIDTH * IrisConfig::PUPIL_RADIUS))
    );
    const int span = static_cast<int>(
      std::ceil(IrisConfig::CENTER_SEARCH * IrisConfig::PUPIL_RADIUS)
    );

    const cv::Point2f center(pupil.x * scale, pupil.y * scale);
    IrisCandidate best = {.iris = {.x = center.x, .y = center.y}};

    for (int dy = -span; dy <= span; ++dy)
    {
      for (int dx = -span; dx <= span; ++dx)
      {
        const IrisCandidate candidate = findCandidate(
          image, reflections, {center.x + dx, center.y + dy}, directions, start,
          count, edge
        );
        if (candidate.score > best.score)
          best = candidate;
      }
    }

    if (best.score <= IrisConfig::SCORE)
    {
      logger::Warning("Detector: No iris boundary found.");
      return types::Circle();
    }

    const float inverse = static_cast<float>(1.0 / scale);
    return types::Circle{
      best.iris.x * inverse, best.iris.y * inverse, best.iris.r * inverse
    };
  }
} // namespace software
