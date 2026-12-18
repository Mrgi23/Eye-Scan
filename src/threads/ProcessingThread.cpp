/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "threads/ProcessingThread.hpp"

#include <QMutexLocker>
#include <opencv2/imgproc.hpp>

namespace
{
  void prepareImage(cv::Mat& input, const types::Circle& iris)
  {
    const int half = static_cast<int>(std::ceil(iris.r));
    const int cx = static_cast<int>(std::lround(iris.x));
    const int cy = static_cast<int>(std::lround(iris.y));

    const cv::Rect bounds(0, 0, input.cols, input.rows);
    const cv::Rect roi(cx - half, cy - half, 2 * half, 2 * half);
    const cv::Rect crop = roi & bounds;
    input = input(crop);
  }
} // namespace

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
      m_condition.wakeOne();
      wait();
    }
  }

  void ProcessingThread::run(Mode mode, const QStringList& args)
  {
    if (isRunning())
    {
      requestInterruption();
      m_condition.wakeOne();
      wait();
    }

    {
      QMutexLocker locker(&m_mutex);

      m_mode = mode;
      m_args = args;
      m_frame.reset();
    }

    start();
  }

  void ProcessingThread::onNewFrame(std::shared_ptr<types::Frame> frame)
  {
    {
      QMutexLocker locker(&m_mutex);
      m_frame = std::move(frame);
    }
    m_condition.wakeOne();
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
    while (!isInterruptionRequested())
    {
      cv::Mat image;
      Mode mode;
      QStringList args;

      {
        QMutexLocker locker(&m_mutex);
        while (!m_frame && !isInterruptionRequested())
          m_condition.wait(&m_mutex);

        if (isInterruptionRequested())
          return;

        image = m_frame->mat();
        mode = m_mode;
        args = m_args;

        m_frame.reset();
      }

      types::EyeFeatures features;
      if (m_detector->find(image, features) != types::Status::SUCCESS)
        continue;

      types::EyeCode code;
      if (m_encoder->encode(image, features, code) != types::Status::SUCCESS)
        continue;

      if (mode == Mode::FIND)
      {
        types::PersonView personView;
        if (m_database.get().find(code, personView) == types::Status::SUCCESS)
          emit newPerson(personView);
      }
      else
      {
        db::Info info;
        info.code = code;

        prepareImage(image, features.iris);
        info.image = image;

        if (mode == Mode::UPDATE)
        {
          if (m_args.size() != 1)
            continue;

          info.id = args[0];
          m_database.get().add(info);
        }
        else if (mode == Mode::REGISTER)
        {
          if (args.size() != 2)
            continue;

          info.firstName = args[0];
          info.lastName = args[1];
          m_database.get().add(info);
        }
      }
    }
  }
} // namespace threads
