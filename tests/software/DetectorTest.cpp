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
    cv::Mat frame;
    types::EyeFeatures features;

    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should fail on an empty frame";
  }

  const int width = 3040;
  const int height = 4056;

  {
    cv::Mat frame(height, width, CV_16UC1, cv::Scalar(65535));
    types::EyeFeatures features;

    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should have not found any contour";
  }

  {
    cv::Mat frame(height, width, CV_16UC1, cv::Scalar(65535));
    cv::circle(frame, cv::Point(width / 2, height / 2), 5, cv::Scalar(0), -1);
    types::EyeFeatures features;

    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should have not found suitable contour";
  }

  const cv::Point center(width / 2, height / 2);

  {
    cv::Mat frame(height, width, CV_16UC1, cv::Scalar(65535));
    cv::ellipse(frame, center, cv::Size(200, 20), 0, 0, 360, cv::Scalar(0), -1);
    types::EyeFeatures features;

    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should have not found pupil";
  }

  {
    cv::Mat frame(height, width, CV_16UC1, cv::Scalar(65535));
    cv::rectangle(
      frame, cv::Point(center.x - 20, center.y - 100),
      cv::Point(center.x + 20, center.y + 100), cv::Scalar(0), -1
    );
    cv::rectangle(
      frame, cv::Point(center.x - 100, center.y - 50),
      cv::Point(center.x + 100, center.y + 50), cv::Scalar(0), -1
    );
    types::EyeFeatures features;

    EXPECT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should have not found pupil";
  }

  {
    cv::Mat frame(height, width, CV_16UC1, cv::Scalar(65535));
    cv::circle(frame, center, 100, cv::Scalar(0), -1);
    types::EyeFeatures features;

    ASSERT_EQ(detector.find(frame, features), types::Status::FAIL)
      << "Detector should find pupil but no iris boundary";
  }

  {
    cv::Mat frame(height, width, CV_16UC1, cv::Scalar(65535));
    cv::circle(frame, center, 300, cv::Scalar(30000), -1);
    cv::circle(frame, center, 100, cv::Scalar(0), -1);
    types::EyeFeatures features;

    ASSERT_EQ(detector.find(frame, features), types::Status::SUCCESS)
      << "Detector should find pupil and iris";

    EXPECT_NEAR(features.pupil.x, center.x, 1.0f)
      << "Pupil x-coordinate should approx the center x-coordinate";
    EXPECT_NEAR(features.pupil.y, center.y, 1.0f)
      << "Pupil y-coordinate should approx the center y-coordinate";
    EXPECT_NEAR(features.pupil.r, 100, 2.0f)
      << "Pupil radius should approx the expected value";

    EXPECT_NEAR(features.iris.x, center.x, 1.0f)
      << "Iris x-coordinate should approx the center x-coordinate";
    EXPECT_NEAR(features.iris.y, center.y, 1.0f)
      << "Iris y-coordinate should approx the center y-coordinate";
    EXPECT_NEAR(features.iris.r, 300, 2.0f)
      << "Iris radius should approx the expected value";
  }
}
