/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#pragma once

#include "utility/Enums.hpp"
#include "utility/Frame.hpp"

#include <string>

/**
 * @namespace hardware
 * @brief Hardware interfaces for low‑level device operations (Camera, DMA, GPU).
 */
namespace hardware
{
  struct CameraControls; // Forward declaration of CameraControls structure

  /**
   * @namespace drivers
   * @brief Low-level hardware driver interfaces.
   */
  namespace drivers
  {
    /**
     * @class ICameraDriver
     * @brief Virtual interface for camera hardware drivers.
     */
    class ICameraDriver
    {
    public:
      virtual ~ICameraDriver() = default;

      virtual void open(const std::string&) = 0;
      virtual bool isOpen() const = 0;
      virtual void connect(bool) = 0;
      virtual void configure(const types::Size&, const CameraControls&) = 0;
      virtual bool isConfigured() const = 0;
      virtual void start() = 0;
      virtual bool capture(types::Frame& frame) = 0;
      virtual void stop() = 0;
      virtual bool isActive() const = 0;
      virtual void close() = 0;
    };
  } // namespace drivers

  /**
   * @class ICamera
   * @brief Virtual interface for camera operations.
   */
  class ICamera
  {
  public:
    virtual ~ICamera() = default;

    /**
     * @brief Initialize a camera by name.
     *
     * @param std::string Camera device name.
     * @return Status::SUCCESS on success,
     *         Status::FAIL on recoverable errors.
     * @throw std::runtime_error on critical failures (camera manager start failure
     * or camera acquisition failure).
     * @throw std::invalid_argument when the specified camera device is not found.
     */
    virtual types::Status open(const std::string&) = 0;

    /**
     * @brief Configure the camera stream and controls.
     *
     * @param types::Size Desired stream size.
     * @param hardware::CameraControls Control configuration parameters.
     * @return Status::SUCCESS on success,
     *         Status::FAIL if configuration fails.
     */
    virtual types::Status configure(const types::Size&, const CameraControls&) = 0;

    /**
     * @brief Start camera streaming.
     *
     * @return Status::SUCCESS on success,
     *         Status::FAIL if streaming cannot be started.
     * @throw std::invalid_argument if camera control configuration is invalid.
     */
    virtual types::Status start() = 0;

    /**
     * @brief Retrieve the next captured frame.
     *
     * @param types::Frame Output frame object to populate.
     * @return Status::SUCCESS if a frame was retrieved,
     *         Status::FAIL if no frame is available.
     * @throw std::runtime_error if the camera stream is lost due to an error.
     */
    virtual types::Status capture(types::Frame&) = 0;

    /**
     * @brief Stop camera streaming.
     *
     * @return Status::SUCCESS on success,
     *         Status::FAIL if stopping fails.
     */
    virtual types::Status stop() = 0;

    /**
     * @brief Close the camera and release all resources.
     *
     * @return Status::SUCCESS on success,
     *         Status::FAIL if closing fails.
     */
    virtual types::Status close() = 0;
  };
} // namespace hardware
