/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "ui/Matcher.hpp"

#include <QTest>
#include <gtest/gtest.h>
#include <opencv2/imgcodecs.hpp>

#include <filesystem>

namespace fs = std::filesystem;

TEST(Matcher, NewPerson)
{
  const fs::path path = fs::temp_directory_path() / "testing_matcher";
  fs::create_directories(path);

  const fs::path imagePath = path / "image.png";
  cv::imwrite(imagePath.string(), cv::Mat(3040, 4056, CV_16UC1, cv::Scalar(65535)));

  types::PersonView person{
    .id = "1",
    .firstName = "John",
    .lastName = "Doe",
    .modifiedAt = "2026-11-24",
    .count = 5,
    .index = 1,
    .image = imagePath.string(),
    .match = 0.95
  };

  ui::Matcher matcher;

  {
    matcher.onNewPerson(person);
    ASSERT_TRUE(QTest::qWaitForWindowExposed(&matcher, 50));

    const QLabel* label = matcher.findChild<QLabel*>("imageLabel");
    ASSERT_NE(label, nullptr);
    ASSERT_FALSE(label->pixmap().isNull());
    EXPECT_FALSE(label->pixmap().size().isEmpty());

    label = matcher.findChild<QLabel*>("matchLabel");
    const QPalette palette = label->palette();
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), "95.00 %");
    EXPECT_EQ(palette.color(QPalette::WindowText), QColor("#7EE787"));

    label = matcher.findChild<QLabel*>("idLabel");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), QString::fromStdString(person.id));

    label = matcher.findChild<QLabel*>("firstNameLabel");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), QString::fromStdString(person.firstName));

    label = matcher.findChild<QLabel*>("lastNameLabel");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), QString::fromStdString(person.lastName));

    label = matcher.findChild<QLabel*>("modifiedAtLabel");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), QString::fromStdString(person.modifiedAt));

    label = matcher.findChild<QLabel*>("countLabel");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), QString::number(person.count));

    label = matcher.findChild<QLabel*>("codeFileLabel");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(
      label->text(), QString::fromStdString(std::format("{}.bin", person.index))
    );

    label = matcher.findChild<QLabel*>("imageFileLabel");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(
      label->text(), QString::fromStdString(std::format("{}.png", person.index))
    );
  }

  {
    person.match = 0.85;
    matcher.onNewPerson(person);
    ASSERT_TRUE(QTest::qWaitForWindowExposed(&matcher, 50));

    const QLabel* label = matcher.findChild<QLabel*>("matchLabel");
    const QPalette palette = label->palette();
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), "85.00 %");
    EXPECT_EQ(palette.color(QPalette::WindowText), QColor("#FFFF00"));
  }

  {
    person.match = 0.75;
    matcher.onNewPerson(person);
    ASSERT_TRUE(QTest::qWaitForWindowExposed(&matcher, 50));

    const QLabel* label = matcher.findChild<QLabel*>("matchLabel");
    const QPalette palette = label->palette();
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->text(), "75.00 %");
    EXPECT_EQ(palette.color(QPalette::WindowText), QColor("#FF0000"));
  }

  fs::remove_all(path);
}
