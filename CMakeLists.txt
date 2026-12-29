# ===== Project Setup =====
cmake_minimum_required(VERSION 3.28)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ===== Project =====
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/version.txt" VERSION LIMIT_COUNT 1)
set_property(
  DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/version.txt"
)
project(EyeScan VERSION "${VERSION}")

# ===== Root Directory =====
get_filename_component(ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}" ABSOLUTE)
set(CMAKE_CONFIG_DIR "${ROOT_DIR}/cmake" CACHE PATH "CMake Configurations")

# ===== Setup =====
include("${CMAKE_CONFIG_DIR}/Utils.cmake")

# ===== Additional Dependencies =====
# ----- YAML-CPP -----
find_package(yaml-cpp REQUIRED)

# ===== Set Variables =====
set(APP_DIR "${ROOT_DIR}/app")
set(OUTPUT_DIR "${ROOT_DIR}/bin" CACHE PATH "Output Directory")
set(MODULE_NAME "eyescanner" CACHE STRING "Output Module Name")

# ===== Add Additional Sources =====
file(GLOB_RECURSE CXX_SOURCES_APPEND "${APP_DIR}/*.hpp" "${APP_DIR}/*.cpp")
list(APPEND CXX_SOURCES "${CXX_SOURCES_APPEND}")

# ===== Executable =====
add_executable(eyescanner_exe "${CXX_SOURCES}")

target_include_directories(eyescanner_exe PRIVATE "${INCLUDE_DIR}")

target_link_libraries(
  eyescanner_exe PRIVATE
  nlohmann_json::nlohmann_json
  OpenCV-armv8::OpenCV-armv8
  OpenGL::EGL
  PkgConfig::GLES2
  PkgConfig::LIBCAMERA
  Qt6::Core
  Qt6::Gui
  Qt6::Network
  Qt6::OpenGLWidgets
  Qt6::Widgets
  Qt6::Xml
  yaml-cpp::yaml-cpp
)

set_target_properties(
  eyescanner_exe PROPERTIES
  OUTPUT_NAME "${MODULE_NAME}"
  RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}"
  BUILD_RPATH "$ORIGIN"
  BUILD_RPATH_USE_ORIGIN TRUE
  INSTALL_RPATH "$ORIGIN"
)

# ===== Package =====
include("${CMAKE_CONFIG_DIR}/Packaging.cmake")
