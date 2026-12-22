/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#pragma once

#include "hardware/Camera.hpp"

#include <yaml-cpp/yaml.h>

#include <filesystem>

namespace fs = std::filesystem;

namespace YAML
{
  /**
   * @brief YAML conversion for types::Size.
   *
   * @tparam types::Size The size object to convert.
   */
  template <> struct convert<types::Size>
  {
    /**
     * @brief Decodes a YAML node into a types::Size object.
     *
     * @param YAML::Node The YAML node containing the size information.
     * @param Types::Size The size object to populate.
     * @return true if decoding was successful, false otherwise.
     */
    static bool decode(const Node& node, types::Size& size)
    {
      if (!node || !node["width"] || !node["height"])
        return false;

      size.width = node["width"].as<size_t>();
      size.height = node["height"].as<size_t>();
      return true;
    }
  };

  /**
   * @brief YAML conversion for hardware::CameraControls.
   *
   * @tparam hardware::CameraControls The camera controls object to convert.
   */
  template <> struct convert<hardware::CameraControls>
  {
    /**
     * @brief Decodes a YAML node into a hardware::CameraControls object.
     *
     * @param node The YAML node containing the camera controls information.
     * @param controls The hardware::CameraControls object to populate.
     * @return true if decoding was successful, false otherwise.
     */
    static bool decode(const Node& node, hardware::CameraControls& controls)
    {
      if (!node || !node["fps"])
        return false;

      controls.fps = node["fps"].as<uint32_t>();

      if (node["auto-exposure"])
        controls.autoExposure = node["auto-exposure"].as<bool>();
      if (node["exposure-time"])
        controls.exposureTime = node["exposure-time"].as<int32_t>();
      if (node["analogue-gain"])
        controls.analogueGain = node["analogue-gain"].as<float>();
      return true;
    }
  };
} // namespace YAML

/**
 * @struct Config
 * @brief Configuration structure for the application.
 *
 * @param std::string The path to the database root.
 * @param std::string The path to the storage authentication file.
 * @param types::Size The feed size for the camera.
 * @param types::Size The capture size for the camera.
 * @param hardware::CameraControls The camera controls configuration.
 */
struct Config
{
  std::string database;
  std::string auth;
  types::Size feed;
  types::Size capture;
  hardware::CameraControls controls;

  /**
   * @brief Construct new Config object.
   *
   * @param file The path to the YAML configuration file. Defaults to "./config.yml".
   */
  Config(const std::string& file = "./config.yml")
  {
    fs::path path("/etc/eyescanner/config.yml");
    if (fs::is_regular_file(file))
      path = file;

    YAML::Node config = YAML::LoadFile(path);

    database = "/var/lib/eyescanner/database";
    if (config["database"] && config["database"]["path"])
      database = config["database"]["path"].as<std::string>();

    auth = "/etc/eyescanner/auth.json";
    if (config["storage"] && config["storage"]["auth"])
      auth = config["storage"]["auth"].as<std::string>();

    config = config["camera"].as<YAML::Node>();
    if (config["feed-size"])
      feed = config["feed-size"].as<types::Size>();
    if (config["capture-size"])
      capture = config["capture-size"].as<types::Size>();
    if (config["controls"])
      controls = config["controls"].as<hardware::CameraControls>();
  }
};
