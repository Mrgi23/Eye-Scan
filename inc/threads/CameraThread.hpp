/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#pragma once

#include "hardware/Camera.hpp"

#include <QObject>
#include <QThread>

/**
 * @namespace threads
 * @brief Thread components for the application.
 */
namespace threads
{
  /**
   * @class CameraThread
   * @brief Thread class for handling camera operations.
   */
  class CameraThread : public QThread
  {
    Q_OBJECT

  public:
    /**
     * @enum Mode
     * @brief Working modes of the camera thread.
     */
    enum class Mode
    {
      FEED,
      CAPTURE
    };

  public:
    /**
     * @brief Constructs new CameraThread object.
     *
     * @param QObject* The parent QObject, default is nullptr.
     */
    explicit CameraThread(QObject* = nullptr);

    /**
     * @brief Destroys the CameraThread object.
     */
    virtual ~CameraThread() override;

    /**
     * @brief Initializes the camera.
     *
     * @return Status::SUCCESS on success,
     *         Status::FAIL otherwise.
     */
    types::Status initialize();

    /**
     * @brief Starts the camera thread.
     *
     * @param Mode The mode of the camera (FEED or CAPTURE).
     * @param types::Size The desired frame size.
     * @param types::CameraControls The control configuration for the camera.
     * @return Status::SUCCESS on success,
     *         Status::FAIL if starting thread fails.
     */
    types::Status run(Mode, const types::Size&, const hardware::CameraControls&);

    /**
     * @brief Stops the camera thread.
     */
    void stop();

  signals:
    /**
     * @brief Signal emitted when a new capture frame is available.
     *
     * @param std::shared_ptr<types::Frame> The shared pointer to the new frame.
     */
    void newCaptureFrame(std::shared_ptr<types::Frame>);

    /**
     * @brief Signal emitted when a new feed frame is available.
     *
     * @param std::shared_ptr<types::Frame> The shared pointer to the new frame.
     */
    void newFeedFrame(std::shared_ptr<types::Frame>);

  protected:
    /**
     * @brief Sets the Camera driver for the CameraThread object.
     *
     * @param std::unique_ptr<hardware::ICamera> Unique pointer to the camera
     * interface.
     */
    void setInterface(std::unique_ptr<hardware::ICamera>);

  private:
    /**
     * @brief The main execution loop of the camera thread.
     *        Continuously captures frames while the thread is running.
     */
    void run() override;

  private:
    std::unique_ptr<hardware::ICamera> m_camera;
    Mode m_mode = Mode::FEED;
  };
} // namespace threads
