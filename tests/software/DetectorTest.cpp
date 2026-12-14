/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "software/Detector.hpp"

#include <gtest/gtest.h>
#include <opencv2/imgproc.hpp>

TEST(Detector, Find)
{
  software::Detector detector;

  {
    types::Frame frame;
    types::EyeFeatures features;
    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should fail on an empty frame";
  }

  const int width = 3040;
  const int height = 4056;

  {
    cv::Mat img(height, width, CV_16UC1, cv::Scalar(65535));
    auto owner = std::make_shared<cv::Mat>(std::move(img));

    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );
    types::EyeFeatures features;
    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should have not found any contour";
  }

  {
    cv::Mat img(height, width, CV_16UC1, cv::Scalar(65535));
    cv::circle(img, cv::Point(width / 2, height / 2), 5, cv::Scalar(0), -1);
    auto owner = std::make_shared<cv::Mat>(std::move(img));

    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );
    types::EyeFeatures features;
    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should have not found suitable contour";
  }

  const cv::Point center(width / 2, height / 2);

  {
    cv::Mat img(height, width, CV_16UC1, cv::Scalar(65535));
    cv::ellipse(img, center, cv::Size(200, 20), 0, 0, 360, cv::Scalar(0), -1);
    auto owner = std::make_shared<cv::Mat>(std::move(img));

    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );
    types::EyeFeatures features;
    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should have not found pupil";
  }

  {
    cv::Mat img(height, width, CV_16UC1, cv::Scalar(65535));
    cv::rectangle(
      img, cv::Point(center.x - 20, center.y - 100),
      cv::Point(center.x + 20, center.y + 100), cv::Scalar(0), -1
    );
    cv::rectangle(
      img, cv::Point(center.x - 100, center.y - 50),
      cv::Point(center.x + 100, center.y + 50), cv::Scalar(0), -1
    );
    auto owner = std::make_shared<cv::Mat>(std::move(img));

    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );
    types::EyeFeatures features;
    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should have not found pupil";
  }

  {
    cv::Mat img(height, width, CV_16UC1, cv::Scalar(65535));

    const int pupilRadius = 100;
    cv::circle(img, center, pupilRadius, cv::Scalar(0), -1);

    auto owner = std::make_shared<cv::Mat>(std::move(img));

    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );
    types::EyeFeatures features;
    ASSERT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should find pupil but no iris boundary";
  }

  {
    cv::Mat img(height, width, CV_16UC1, cv::Scalar(65535));

    const int irisRadius = 300;
    cv::circle(img, center, irisRadius, cv::Scalar(30000), -1);

    const int pupilRadius = 100;
    cv::circle(img, center, pupilRadius, cv::Scalar(0), -1);

    auto owner = std::make_shared<cv::Mat>(std::move(img));

    types::Frame frame(
      reinterpret_cast<uint16_t*>(owner->data),
      types::Size{
        static_cast<size_t>(owner->cols), static_cast<size_t>(owner->rows)
      },
      owner->step, owner
    );
    types::EyeFeatures features;
    ASSERT_EQ(detector.find(frame, features), types::Status::SUCCESS)
      << "Detector should find pupil and iris";

    EXPECT_NEAR(features.pupil.x, center.x, 1.0f);
    EXPECT_NEAR(features.pupil.y, center.y, 1.0f);
    EXPECT_NEAR(features.pupil.r, pupilRadius, 2.0f);

    EXPECT_NEAR(features.iris.x, center.x, 1.0f);
    EXPECT_NEAR(features.iris.y, center.y, 1.0f);
    EXPECT_NEAR(features.iris.r, irisRadius, 2.0f);
  }
}
