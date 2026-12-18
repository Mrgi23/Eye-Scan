/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "threads/InputThread.hpp"

#include <QSignalSpy>
#include <QTest>
#include <gtest/gtest.h>

#include <cstring>
#include <iostream>
#include <sstream>
#include <unistd.h>

namespace
{
  class StdinPipe
  {
  public:
    StdinPipe()
    {
      if (pipe(m_pipe) == -1)
        return;

      m_originalStdin = dup(STDIN_FILENO);
      if (m_originalStdin == -1 || dup2(m_pipe[0], STDIN_FILENO) == -1)
        return;

      ::close(m_pipe[0]);
      m_pipe[0] = -1;
      m_isRedirected = true;
    }

    ~StdinPipe()
    {
      if (m_isRedirected)
        dup2(m_originalStdin, STDIN_FILENO);

      if (m_originalStdin != -1)
        ::close(m_originalStdin);
      if (m_pipe[0] != -1)
        ::close(m_pipe[0]);
      if (m_pipe[1] != -1)
        ::close(m_pipe[1]);

      std::cin.clear();
    }

    bool isValid() const
    {
      return m_isRedirected;
    }

    ssize_t write(const char* data, size_t size) const
    {
      return ::write(m_pipe[1], data, size);
    }

    void close()
    {
      if (m_pipe[1] != -1)
      {
        ::close(m_pipe[1]);
        m_pipe[1] = -1;
      }
    }

  private:
    int m_pipe[2] = {-1, -1};
    int m_originalStdin = -1;
    bool m_isRedirected = false;
  };
} // namespace

TEST(InputThread, Stop)
{
  std::stringstream threadOutput;
  auto* oldBuf = std::cout.rdbuf(threadOutput.rdbuf());

  StdinPipe input;
  ASSERT_TRUE(input.isValid()) << "Failed to redirect standard input";

  threads::InputThread thread;
  thread.start();
  QTest::qWait(50);
  EXPECT_TRUE(thread.isRunning()) << "InputThread failed to start";

  thread.stop();
  QTest::qWait(50);
  EXPECT_FALSE(thread.isRunning()) << "InputThread failed to stop";

  thread.stop();
  QTest::qWait(50);
  EXPECT_FALSE(thread.isRunning()) << "InputThread should still be stopped";

  std::cout.rdbuf(oldBuf);
}

TEST(InputThread, NewInput)
{
  std::stringstream threadOutput;
  auto* oldBuf = std::cout.rdbuf(threadOutput.rdbuf());
  StdinPipe stdInput;
  ASSERT_TRUE(stdInput.isValid()) << "Failed to redirect standard input";

  threads::InputThread thread;
  QSignalSpy spy(&thread, &threads::InputThread::newInput);
  ASSERT_TRUE(spy.isValid()
  ) << "Failed to create QSignalSpy for InputThread::newInput";

  thread.start();
  QTest::qWait(50);
  ASSERT_TRUE(thread.isRunning()) << "InputThread failed to start";

  const char* msg = "hello\n";
  ASSERT_EQ(
    stdInput.write(msg, std::strlen(msg)), static_cast<ssize_t>(std::strlen(msg))
  );
  QTest::qWait(50);
  ASSERT_EQ(
    spy.count(), 1
  ) << "InputThread did not emit the expected number of signals";

  QList<QVariant> args = spy.takeFirst();
  QString input = args.at(0).toString();
  EXPECT_EQ(input, "hello") << "InputThread did not emit the expected input";

  thread.stop();
  QTest::qWait(50);

  std::cout.rdbuf(oldBuf);
}

TEST(InputThread, NoNewInput)
{
  {
    std::stringstream threadOutput;
    auto* oldBuf = std::cout.rdbuf(threadOutput.rdbuf());

    threads::InputThread thread;
    QSignalSpy spy(&thread, &threads::InputThread::newInput);
    ASSERT_TRUE(spy.isValid())
      << "Failed to create QSignalSpy for InputThread::newInput";

    thread.start();
    QTest::qWait(50);
    EXPECT_EQ(spy.count(), 0)
      << "InputThread emitted unexpected signals when there was no new input";

    thread.stop();
    QTest::qWait(50);

    std::cout.rdbuf(oldBuf);
  }

  {
    std::stringstream threadOutput;
    auto* oldBuf = std::cout.rdbuf(threadOutput.rdbuf());

    StdinPipe stdInput;
    ASSERT_TRUE(stdInput.isValid()) << "Failed to redirect standard input";

    threads::InputThread thread;

    QSignalSpy spy(&thread, &threads::InputThread::newInput);
    ASSERT_TRUE(spy.isValid())
      << "Failed to create QSignalSpy for InputThread::newInput";

    thread.start();
    stdInput.close();

    QTest::qWait(50);
    EXPECT_FALSE(thread.isRunning())
      << "InputThread should stop when standard input is closed";

    EXPECT_EQ(spy.count(), 0)
      << "InputThread emitted unexpected signals after standard input was closed";

    std::cout.rdbuf(oldBuf);
  }
}
