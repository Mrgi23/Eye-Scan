/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "software/Encoder.hpp"

#include <gtest/gtest.h>
#include <opencv2/imgproc.hpp>

TEST(Encoder, Encode)
{
  software::Encoder encoder;

  {
    types::Frame frame;
    types::EyeFeatures features;
    types::EyeCode code;
    EXPECT_EQ(encoder.encode(frame, features, code), types::Status::FAIL)
      << "Encoder should fail on an empty frame";
  }

  const int width = 3040;
  const int height = 4056;

  {
    cv::Mat image(height, width, CV_16UC1, cv::Scalar(30000));
    cv::circle(
      image, cv::Point(width / 2, height / 2), 120, cv::Scalar(1000), cv::FILLED
    );
    auto owner = std::make_shared<cv::Mat>(std::move(image));

    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );

    types::EyeFeatures features{
      {width / 2.0f, height / 2.0f, 120.0f}, {width / 2.0f, height / 2.0f, 260.0f}
    };
    types::EyeCode code;

    EXPECT_EQ(encoder.encode(frame, features, code), types::Status::SUCCESS)
      << "Encoder should succeed on a valid frame with valid features";
    EXPECT_GT(code.data.count(), 0u) << "Encoded eye code should have non-zero data";
  }

  {
    cv::Mat image(height, width, CV_16UC1, cv::Scalar(30000));

    auto owner = std::make_shared<cv::Mat>(std::move(image));
    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );

    types::EyeFeatures features{
      {-1000.0f, -1000.0f, 120.0f}, {-1000.0f, -1000.0f, 260.0f}
    };

    types::EyeCode code;
    EXPECT_EQ(encoder.encode(frame, features, code), types::Status::SUCCESS)
      << "Encoder should succeed on a valid frame with valid features";
    EXPECT_EQ(code.mask.count(), 0u)
      << "Mask should be empty for invalid eye features";
  }

  {
    cv::Mat image(height, width, CV_16UC1, cv::Scalar(30000));
    cv::circle(
      image, cv::Point(width / 2, height / 2), 120, cv::Scalar(1000), cv::FILLED
    );
    auto owner = std::make_shared<cv::Mat>(std::move(image));

    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );

    types::EyeFeatures features{
      {width / 2.0f, height / 2.0f, 120.0f}, {width / 2.0f, height / 2.0f, 260.0f}
    };
    types::EyeCode code1;
    types::EyeCode code2;

    ASSERT_EQ(encoder.encode(frame, features, code1), types::Status::SUCCESS)
      << "Encoder should succeed on a valid frame with valid features";
    ASSERT_EQ(encoder.encode(frame, features, code2), types::Status::SUCCESS)
      << "Encoder should succeed on a valid frame with valid features";
    EXPECT_EQ(code1.data, code2.data)
      << "Encoded eye codes should have identical data";
  }
}
