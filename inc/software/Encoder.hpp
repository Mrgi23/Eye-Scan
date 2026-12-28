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
  class Encoder
  {
  public:
    /**
     * @brief Constructs new Encoder object.
     */
    Encoder() noexcept = default;

    /**
     * @brief Destroys the Encoder object.
     */
    virtual ~Encoder() = default;

    DISABLE_COPY_AND_MOVE(Encoder);

    /**
     * @brief Encodes the given eye features into the code.
     *
     * @param cv::Mat The frame containing the eye features.
     * @param types::EyeFeatures The detected eye features to encode.
     * @param types::EyeCode The output encoded eye code.
     * @return Status::SUCCESS if encoding was successful,
     *         Status::FAIL if the frame is empty or the features are invalid.
     */
    virtual types::Status
    encode(const cv::Mat&, const types::EyeFeatures&, types::EyeCode&);

  private:
    /**
     * @brief Unwraps the iris region into a fixed-size rectangular image (rubber
     * sheet model), using anti-aliased bilinear sampling.
     *
     * @param cv::Mat The floating-point image to normalize.
     * @param types::EyeFeatures The detected eye features.
     * @param cv::Mat The output mask of samples that fall inside the image.
     * @return cv::Mat The normalized eye region.
     */
    static cv::Mat normalize(const cv::Mat&, const types::EyeFeatures&, cv::Mat&);

    /**
     * @brief Generates a mask excluding specular reflections and eyelid or
     * eyelash occlusions from the normalized eye region.
     *
     * @param cv::Mat The normalized image to generate the mask for.
     * @param cv::Mat The mask of samples that fall inside the image.
     */
    static void mask(const cv::Mat&, cv::Mat&);

    /**
     * @brief Smooths the normalized eye region along the radial axis.
     *
     * @param cv::Mat The normalized image to enhance.
     * @return cv::Mat The enhanced eye region.
     */
    static cv::Mat enhance(const cv::Mat&);

    /**
     * @brief Applies log-Gabor filtering to the given eye region.
     *
     * @param cv::Mat The enhanced image to filter.
     * @return cv::Mat The filtered eye region.
     */
    static cv::Mat logGabor(const cv::Mat&);

    /**
     * @brief Encodes the given eye region into a bitset. Bits with a weak filter
     * response (fragile bits) are excluded through the mask.
     *
     * @param cv::Mat The filtered image to encode.
     * @param cv::Mat The mask for the eye region.
     * @return types::EyeCode The encoded eye region.
     */
    static types::EyeCode encode(const cv::Mat&, const cv::Mat&);
  };
} // namespace software
