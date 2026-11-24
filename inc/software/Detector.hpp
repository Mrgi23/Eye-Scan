/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#pragma once

#include "utility/Enums.hpp"
#include "utility/Macros.hpp"
#include "utility/Types.hpp"

#include <opencv2/core/mat.hpp>

/**
 * @namespace software
 * @brief Contains software components for eye detection and recognition.
 */
namespace software
{
  /**
   * @class Detector
   * @brief Detects eye features, including pupil and iris.
   */
  class Detector
  {
  public:
    /**
     * @brief Constructs new Detector object.
     */
    Detector() noexcept = default;

    /**
     * @brief Destroys the Detector object.
     */
    virtual ~Detector() = default;

    DISABLE_COPY_AND_MOVE(Detector)

    /**
     * @brief Finds the pupil and iris within the given frame.
     *
     * @param cv::Mat The frame to analyze.
     * @param types::EyeFeatures The map to store the detected pupil and iris
     * regions.
     * @return Status::SUCCESS if an eye region was found,
     *         Status::FAIL if the eye region was not found.
     */
    virtual types::Status find(const cv::Mat&, types::EyeFeatures&);

  private:
    /**
     * @brief Finds the pupil within the given image.
     *
     * @param cv::Mat The image to analyze.
     * @return types::Circle The detected pupil circle.
     */
    static types::Circle findPupil(const cv::Mat&);

    /**
     * @brief Finds the iris within the given image and pupil circle.
     *
     * @param cv::Mat The image to analyze.
     * @param types::Circle The detected pupil circle.
     * @return types::Circle The detected iris circle.
     */
    static types::Circle findIris(const cv::Mat&, const types::Circle&);
  };
} // namespace software
