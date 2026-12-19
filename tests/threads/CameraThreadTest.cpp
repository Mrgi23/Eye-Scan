/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "threads/CameraThread.hpp"

#include <QSignalSpy>
#include <QTest>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::StrictMock;

class MockCamera : public hardware::ICamera
{
public:
  MOCK_METHOD(types::Status, open, (const std::string&), (override));
  MOCK_METHOD(
    types::Status, configure, (const types::Size&, const hardware::CameraControls&),
    (override)
  );
  MOCK_METHOD(types::Status, start, (), (override));
  MOCK_METHOD(types::Status, stop, (), (override));
  MOCK_METHOD(types::Status, capture, (types::Frame&), (override));
  MOCK_METHOD(types::Status, close, (), (override));
};

class CameraThreadTest : public threads::CameraThread
{
public:
  void setInterface(std::unique_ptr<MockCamera> camera)
  {
    threads::CameraThread::setInterface(std::move(camera));
  }
};

using Mode = threads::CameraThread::Mode;

TEST(CameraThread, Initialize)
{
  using ::testing::Return;

  {
    auto camera = std::make_unique<StrictMock<MockCamera>>();
    EXPECT_CALL(*camera, open("imx477")).WillOnce(Return(types::Status::FAIL));
    EXPECT_CALL(*camera, close).Times(1);

    CameraThreadTest thread;
    thread.setInterface(std::move(camera));
    EXPECT_EQ(thread.initialize(), types::Status::FAIL)
      << "CameraThread did not fail to initialize";
  }

  {
    auto camera = std::make_unique<StrictMock<MockCamera>>();
    EXPECT_CALL(*camera, open("imx477")).WillOnce(Return(types::Status::SUCCESS));
    EXPECT_CALL(*camera, close).Times(1);

    CameraThreadTest thread;
    thread.setInterface(std::move(camera));
    EXPECT_EQ(thread.initialize(), types::Status::SUCCESS)
      << "CameraThread failed to initialize";
  }
}

TEST(CameraThread, Run)
{
  using ::testing::Return;

  {
    auto camera = std::make_unique<StrictMock<MockCamera>>();
    EXPECT_CALL(*camera, configure).WillOnce(Return(types::Status::FAIL));
    EXPECT_CALL(*camera, close).Times(1);

    CameraThreadTest thread;
    thread.setInterface(std::move(camera));
    EXPECT_EQ(thread.run(Mode::FEED, {}, {}), types::Status::FAIL)
      << "CameraThread did not fail to start. Camera configuration failed";
    QTest::qWait(50);
    EXPECT_FALSE(thread.isRunning()) << "CameraThread should not be running";
  }

  {
    auto camera = std::make_unique<StrictMock<MockCamera>>();
    EXPECT_CALL(*camera, configure).WillOnce(Return(types::Status::SUCCESS));
    EXPECT_CALL(*camera, start).WillOnce(Return(types::Status::FAIL));
    EXPECT_CALL(*camera, close).Times(1);

    CameraThreadTest thread;
    thread.setInterface(std::move(camera));
    EXPECT_EQ(thread.run(Mode::CAPTURE, {}, {}), types::Status::FAIL)
      << "CameraThread did not fail to start. Camera start failed";
    QTest::qWait(50);
    EXPECT_FALSE(thread.isRunning()) << "CameraThread should not be running";
  }

  {
    using ::testing::AnyNumber;

    auto camera = std::make_unique<StrictMock<MockCamera>>();
    EXPECT_CALL(*camera, configure)
      .Times(2)
      .WillRepeatedly(Return(types::Status::SUCCESS));
    EXPECT_CALL(*camera, start)
      .Times(2)
      .WillRepeatedly(Return(types::Status::SUCCESS));
    EXPECT_CALL(*camera, capture).Times(AnyNumber());
    EXPECT_CALL(*camera, stop).Times(2);
    EXPECT_CALL(*camera, close).Times(1);

    CameraThreadTest thread;
    thread.setInterface(std::move(camera));
    thread.run(Mode::FEED, {}, {});
    QTest::qWait(50);
    EXPECT_TRUE(thread.isRunning()) << "CameraThread failed to start";

    thread.run(Mode::CAPTURE, {}, {});
    QTest::qWait(50);
  }
}

TEST(CameraThread, Stop)
{
  using ::testing::AnyNumber;
  using ::testing::Return;

  auto camera = std::make_unique<StrictMock<MockCamera>>();
  EXPECT_CALL(*camera, configure).WillOnce(Return(types::Status::SUCCESS));
  EXPECT_CALL(*camera, start).WillOnce(Return(types::Status::SUCCESS));
  EXPECT_CALL(*camera, capture).Times(AnyNumber());
  EXPECT_CALL(*camera, stop).Times(1);
  EXPECT_CALL(*camera, close).Times(1);

  CameraThreadTest thread;
  thread.setInterface(std::move(camera));
  thread.run(Mode::FEED, {}, {});
  QTest::qWait(50);

  thread.stop();
  QTest::qWait(50);
  EXPECT_FALSE(thread.isRunning()) << "CameraThread failed to stop";

  thread.stop();
  QTest::qWait(50);
  EXPECT_FALSE(thread.isRunning()) << "CameraThread should still be stopped";
}

TEST(CameraThread, NewFrame)
{
  using ::testing::AnyNumber;
  using ::testing::Return;

  auto snapshot = [&](types::Frame& outFrame)
  {
    QTest::qWait(5);

    auto buffer = std::shared_ptr<uint16_t[]>(new uint16_t[50]);
    buffer.get()[0] = 23;
    buffer.get()[1] = 42;

    types::Size size{5, 10};
    size_t stride = 20;

    outFrame = types::Frame(buffer.get(), size, stride, buffer);
    return types::Status::SUCCESS;
  };

  {
    auto camera = std::make_unique<StrictMock<MockCamera>>();
    EXPECT_CALL(*camera, configure).WillOnce(Return(types::Status::SUCCESS));
    EXPECT_CALL(*camera, start).WillOnce(Return(types::Status::SUCCESS));
    EXPECT_CALL(*camera, capture).WillRepeatedly(snapshot);
    EXPECT_CALL(*camera, stop).Times(1);
    EXPECT_CALL(*camera, close).Times(1);

    CameraThreadTest thread;
    thread.setInterface(std::move(camera));

    QSignalSpy spy(&thread, &threads::CameraThread::newFeedFrame);
    ASSERT_TRUE(spy.isValid())
      << "Failed to create QSignalSpy for CameraThread::newFeedFrame";

    thread.run(Mode::FEED, {}, {});
    QTest::qWait(50);
    ASSERT_TRUE(thread.isRunning())
      << "CameraThread should be running after starting";
    thread.stop();

    ASSERT_GT(spy.count(), 0) << "CameraThread did not emit newFeedFrame signal";
    QList<QVariant> args = spy.takeFirst();
    auto emittedFrame = args.at(0).value<std::shared_ptr<types::Frame>>();
    ASSERT_NE(emittedFrame, nullptr) << "Emitted frame is null";

    cv::Mat frame = emittedFrame->mat();
    ASSERT_EQ(frame.rows, 10) << "Emitted frame height is incorrect";
    ASSERT_EQ(frame.cols, 5) << "Emitted frame width is incorrect";
    EXPECT_EQ(frame.type(), CV_16UC1) << "Emitted frame type is incorrect";
  }

  {
    auto camera = std::make_unique<StrictMock<MockCamera>>();
    EXPECT_CALL(*camera, configure).WillOnce(Return(types::Status::SUCCESS));
    EXPECT_CALL(*camera, start).WillOnce(Return(types::Status::SUCCESS));
    EXPECT_CALL(*camera, capture).WillOnce(snapshot);
    EXPECT_CALL(*camera, stop).Times(1);
    EXPECT_CALL(*camera, close).Times(1);

    CameraThreadTest thread;
    thread.setInterface(std::move(camera));

    QSignalSpy spy(&thread, &threads::CameraThread::newCaptureFrame);
    ASSERT_TRUE(spy.isValid())
      << "Failed to create QSignalSpy for CameraThread::newCaptureFrame";

    thread.run(Mode::CAPTURE, {}, {});
    QTest::qWait(200);
    ASSERT_FALSE(thread.isRunning())
      << "CameraThread should not be running after execution";

    ASSERT_EQ(spy.count(), 1)
      << "CameraThread did not emit newCaptureFrame signal exactly once";
    QList<QVariant> args = spy.takeFirst();
    auto emittedFrame = args.at(0).value<std::shared_ptr<types::Frame>>();
    ASSERT_NE(emittedFrame, nullptr) << "Emitted frame is null";

    cv::Mat frame = emittedFrame->mat();
    ASSERT_EQ(frame.rows, 10) << "Emitted frame height is incorrect";
    ASSERT_EQ(frame.cols, 5) << "Emitted frame width is incorrect";
    EXPECT_EQ(frame.type(), CV_16UC1) << "Emitted frame type is incorrect";
  }
}
