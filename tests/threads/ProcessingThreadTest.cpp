/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "threads/ProcessingThread.hpp"

#include <QSignalSpy>
#include <QTest>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <atomic>

class MockDatabase : public db::Database
{
public:
  MOCK_METHOD(types::Status, add, (const db::Info&), (override));
  MOCK_METHOD(
    types::Status, find, (const types::EyeCode&, types::PersonView&), (override)
  );
};

class MockDetector : public software::Detector
{
public:
  MOCK_METHOD(
    types::Status, find, (const cv::Mat&, types::EyeFeatures&), (override)
  );
};

class MockEncoder : public software::Encoder
{
public:
  MOCK_METHOD(
    types::Status, encode,
    (const cv::Mat&, const types::EyeFeatures&, types::EyeCode&), (override)
  );
};

class ProcessingThreadTest : public threads::ProcessingThread
{
public:
  void setDatabase(MockDatabase& database)
  {
    threads::ProcessingThread::setDatabase(database);
  }

  void setDetector(std::unique_ptr<MockDetector> detector)
  {
    threads::ProcessingThread::setDetector(std::move(detector));
  }

  void setEncoder(std::unique_ptr<MockEncoder> encoder)
  {
    threads::ProcessingThread::setEncoder(std::move(encoder));
  }
};

using Mode = threads::ProcessingThread::Mode;

TEST(ProcessingThread, Run)
{
  using ::testing::Return;

  {
    MockDatabase database;

    auto detector = std::make_unique<MockDetector>();
    EXPECT_CALL(*detector, find).WillOnce(Return(types::Status::FAIL));

    auto encoder = std::make_unique<MockEncoder>();

    ProcessingThreadTest thread;
    thread.setDatabase(database);
    thread.setDetector(std::move(detector));
    thread.setEncoder(std::move(encoder));

    thread.run(Mode::REGISTER, {}, std::make_shared<types::Frame>());
    QTest::qWait(200);
    EXPECT_FALSE(thread.isRunning())
      << "ProcessingThread should not be running after execution";
  }

  {
    MockDatabase database;

    auto detector = std::make_unique<MockDetector>();
    EXPECT_CALL(*detector, find).WillOnce(Return(types::Status::SUCCESS));

    auto encoder = std::make_unique<MockEncoder>();
    EXPECT_CALL(*encoder, encode).WillOnce(Return(types::Status::FAIL));

    ProcessingThreadTest thread;
    thread.setDatabase(database);
    thread.setDetector(std::move(detector));
    thread.setEncoder(std::move(encoder));

    thread.run(Mode::REGISTER, {}, std::make_shared<types::Frame>());
    QTest::qWait(200);
    EXPECT_FALSE(thread.isRunning())
      << "ProcessingThread should not be running after execution";
  }

  {
    using ::testing::AnyNumber;

    MockDatabase database;

    auto detector = std::make_unique<MockDetector>();
    EXPECT_CALL(*detector, find)
      .Times(AnyNumber())
      .WillRepeatedly(Return(types::Status::SUCCESS));

    auto encoder = std::make_unique<MockEncoder>();
    EXPECT_CALL(*encoder, encode)
      .Times(AnyNumber())
      .WillRepeatedly(Return(types::Status::SUCCESS));

    ProcessingThreadTest thread;
    thread.setDatabase(database);
    thread.setDetector(std::move(detector));
    thread.setEncoder(std::move(encoder));

    thread.run(Mode::REGISTER, {}, std::make_shared<types::Frame>());
    EXPECT_TRUE(thread.isRunning()) << "ProcessingThread should be in mid execution";
    thread.run(Mode::UPDATE, {}, std::make_shared<types::Frame>());
  }

  {
    using ::testing::AnyNumber;

    MockDatabase database;
    EXPECT_CALL(database, add).Times(AnyNumber());

    auto detector = std::make_unique<MockDetector>();
    EXPECT_CALL(*detector, find)
      .Times(AnyNumber())
      .WillRepeatedly(Return(types::Status::SUCCESS));

    auto encoder = std::make_unique<MockEncoder>();
    EXPECT_CALL(*encoder, encode)
      .Times(AnyNumber())
      .WillRepeatedly(Return(types::Status::SUCCESS));

    ProcessingThreadTest thread;
    thread.setDatabase(database);
    thread.setDetector(std::move(detector));
    thread.setEncoder(std::move(encoder));

    thread.run(
      Mode::REGISTER, {"FirstName", "LastName"}, std::make_shared<types::Frame>()
    );
    EXPECT_TRUE(thread.isRunning()) << "ProcessingThread should be in mid execution";
    thread.run(Mode::UPDATE, {"UUID"}, std::make_shared<types::Frame>());
  }
}

TEST(ProcessingThread, NewPerson)
{
  using ::testing::Return;

  MockDatabase database;
  EXPECT_CALL(database, find)
    .WillOnce(
      [](const types::EyeCode&, types::PersonView& outPerson)
      {
        outPerson.id = "UUID";
        outPerson.firstName = "FirstName";
        outPerson.lastName = "LastName";
        return types::Status::SUCCESS;
      }
    );

  auto detector = std::make_unique<MockDetector>();
  EXPECT_CALL(*detector, find).WillOnce(Return(types::Status::SUCCESS));

  auto encoder = std::make_unique<MockEncoder>();
  EXPECT_CALL(*encoder, encode).WillOnce(Return(types::Status::SUCCESS));

  ProcessingThreadTest thread;
  thread.setDatabase(database);
  thread.setDetector(std::move(detector));
  thread.setEncoder(std::move(encoder));

  QSignalSpy spy(&thread, &threads::ProcessingThread::newPerson);
  ASSERT_TRUE(spy.isValid()
  ) << "Failed to create QSignalSpy for ProcessingThread::newPerson";

  thread.run(Mode::FIND, {}, std::make_shared<types::Frame>());
  QTest::qWait(200);
  EXPECT_FALSE(thread.isRunning())
    << "ProcessingThread should not be running after execution";

  ASSERT_EQ(spy.count(), 1) << "ProcessingThread did not emit newPerson signal";
  QList<QVariant> args = spy.takeFirst();
  auto emittedPerson = args.at(0).value<types::PersonView>();
  EXPECT_EQ(emittedPerson.id, "UUID");
  EXPECT_EQ(emittedPerson.firstName, "FirstName");
  EXPECT_EQ(emittedPerson.lastName, "LastName");
}
