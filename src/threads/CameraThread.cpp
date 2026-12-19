/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "threads/CameraThread.hpp"
#include "utility/Logger.hpp"

namespace threads
{
  CameraThread::CameraThread(QObject* parent)
    : QThread(parent), m_camera(std::make_unique<hardware::Camera>())
  {
  }

  CameraThread::~CameraThread()
  {
    stop();
    m_camera->close();
  }

  types::Status CameraThread::initialize()
  {
    return m_camera->open("imx477");
  }

  types::Status CameraThread::run(
    Mode mode, const types::Size& size, const hardware::CameraControls& config
  )
  {
    stop();
    m_mode = mode;

    if (m_camera->configure(size, config) == types::Status::FAIL)
      return types::Status::FAIL;

    if (m_camera->start() == types::Status::FAIL)
      return types::Status::FAIL;

    start();
    return types::Status::SUCCESS;
  }

  void CameraThread::stop()
  {
    if (isRunning())
    {
      requestInterruption();
      wait();
    }
  }

  void CameraThread::setInterface(std::unique_ptr<hardware::ICamera> camera)
  {
    m_camera = std::move(camera);
  }

  void CameraThread::run()
  {
    while (!isInterruptionRequested())
    {
      types::Frame frame;
      if (m_camera->capture(frame) == types::Status::FAIL)
        continue;

      if (m_mode == Mode::FEED)
      {
        emit newFeedFrame(std::make_shared<types::Frame>(std::move(frame)));
        continue;
      }

      if (m_mode == Mode::CAPTURE)
      {
        emit newCaptureFrame(std::make_shared<types::Frame>(std::move(frame)));
        break;
      }
    }

    m_camera->stop();
  }
} // namespace threads
