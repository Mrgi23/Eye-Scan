/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#pragma once

#include "database/Database.hpp"
#include "software/Detector.hpp"
#include "software/Encoder.hpp"
#include "utility/Frame.hpp"

#include <QMutex>
#include <QObject>
#include <QStringList>
#include <QThread>
#include <QWaitCondition>

#include <functional>
#include <memory>

/**
 * @namespace threads
 * @brief Thread components for the application.
 */
namespace threads
{
  /**
   * @class ProcessingThread
   * @brief Processes one frame per run, then finishes.
   *
   * Each new frame starts the thread, which processes that frame once and exits.
   * The caller decides when to send the next frame. A frame that arrives while
   * the previous one is still being processed is dropped.
   *
   * All slots must be called from the thread that owns this object.
   */
  class ProcessingThread : public QThread
  {
    Q_OBJECT

  public:
    /**
     * @enum Mode
     * @brief Working modes of the processing thread.
     */
    enum class Mode
    {
      REGISTER,
      UPDATE,
      FIND
    };

  public:
    /**
     * @brief Constructs new ProcessingThread object.
     *
     * @param QObject* The parent QObject, default is nullptr.
     */
    explicit ProcessingThread(QObject* = nullptr);

    /**
     * @brief Destroys the ProcessingThread object.
     *        Waits for a running job to finish.
     */
    virtual ~ProcessingThread() override;

  public:
    /**
     * @brief Slot called when a new input is received.
     *
     * @param Mode The mode applied to the next processed frame.
     * @param QStringList The arguments associated with the command. Default is an
     * empty list.
     */
    void run(Mode, const QStringList& = {});

  public slots:
    /**
     * @brief Slot called when a new frame is available.
     *
     * @param std::shared_ptr<types::Frame> The shared pointer to the new frame.
     */
    void onNewFrame(std::shared_ptr<types::Frame>);

  signals:
    /**
     * @brief Signal emitted when a person is found in the database.
     *
     * @param types::PersonView The view of the found person.
     */
    void newPerson(const types::PersonView&);

  protected:
    /**
     * @brief Sets the Database for the ProcessingThread object.
     *
     * @param db::Database& Reference to the database interface.
     */
    void setDatabase(db::Database&);

    /**
     * @brief Sets the Finder for the ProcessingThread object.
     *
     * @param std::unique_ptr<software::Finder> Unique pointer to the finder
     * interface.
     */
    void setDetector(std::unique_ptr<software::Detector>);

    /**
     * @brief Sets the Encoder for the ProcessingThread object.
     *
     * @param std::unique_ptr<software::Encoder> Unique pointer to the encoder
     * interface.
     */
    void setEncoder(std::unique_ptr<software::Encoder>);

  private:
    /**
     * @brief Processes the current frame once.
     */
    void run() override;

  private:
    std::reference_wrapper<db::Database> m_database;
    std::unique_ptr<software::Detector> m_detector;
    std::unique_ptr<software::Encoder> m_encoder;

    QMutex m_mutex;
    QWaitCondition m_condition;

    std::shared_ptr<types::Frame> m_frame;
    Mode m_mode = Mode::FIND;
    QStringList m_args;
  };
} // namespace threads
