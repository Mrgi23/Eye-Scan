/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "threads/InputThread.hpp"

#include <QString>

#include <iostream>
#include <poll.h>
#include <string>
#include <unistd.h>

namespace threads
{
  InputThread::InputThread(QObject* parent) : QThread(parent)
  {
  }

  InputThread::~InputThread()
  {
    stop();
  }

  void InputThread::stop()
  {
    if (isRunning())
    {
      requestInterruption();
      wait();
    }
  }

  void InputThread::run()
  {
    pollfd fd{STDIN_FILENO, POLLIN, 0};
    std::string input;

    std::cout << "> " << std::flush;
    while (!isInterruptionRequested())
    {
      const int ready = poll(&fd, 1, 50);
      if (ready == 0)
        continue;

      if (ready < 0 || !(fd.revents & POLLIN) || !std::getline(std::cin, input))
        break;

      if (!input.empty())
        emit newInput(QString::fromStdString(input));

      std::cout << "> " << std::flush;
    }
  }
} // namespace threads
