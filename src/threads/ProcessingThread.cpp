/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "threads/ProcessingThread.hpp"

#include <QMutexLocker>

namespace threads
{
  ProcessingThread::ProcessingThread(QObject* parent)
    : QThread(parent), m_database(db::Database::instance()),
      m_detector(std::make_unique<software::Detector>()),
      m_encoder(std::make_unique<software::Encoder>())
  {
  }

  ProcessingThread::~ProcessingThread()
  {
    if (isRunning())
    {
      requestInterruption();
      wait();
    }
  }

  void ProcessingThread::run(
    Mode mode, const QStringList& args, std::shared_ptr<types::Frame> frame
  )
  {
    if (isRunning())
    {
      requestInterruption();
      wait();
    }

    m_mode = mode;
    m_args = args;
    m_frame = std::move(frame);
    start();
  }

  void ProcessingThread::setDatabase(db::Database& database)
  {
    m_database = database;
  }

  void ProcessingThread::setDetector(std::unique_ptr<software::Detector> detector)
  {
    m_detector = std::move(detector);
  }

  void ProcessingThread::setEncoder(std::unique_ptr<software::Encoder> encoder)
  {
    m_encoder = std::move(encoder);
  }

  void ProcessingThread::run()
  {
    const cv::Mat frame = m_frame->mat();

    types::EyeFeatures features;
    if (m_detector->find(frame, features) != types::Status::SUCCESS)
      return;

    types::EyeCode code;
    if (m_encoder->encode(frame, features, code) != types::Status::SUCCESS)
      return;

    if (m_mode == Mode::FIND)
    {
      types::PersonView personView;
      if (m_database.get().find(code, personView) == types::Status::SUCCESS)
        emit newPerson(personView);
    }
    else
    {
      db::Info info;
      info.code = code;
      info.image = frame;

      if (m_mode == Mode::UPDATE)
      {
        if (m_args.size() != 1)
          return;

        info.id = QUuid::fromString(m_args[0]);
        m_database.get().add(info);
      }
      else if (m_mode == Mode::REGISTER)
      {
        if (m_args.size() != 2)
          return;

        info.firstName = m_args[0];
        info.lastName = m_args[1];
        m_database.get().add(info);
      }
    }
  }
} // namespace threads
