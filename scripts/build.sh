#!/usr/bin/env bash

set -euo pipefail

# Collect command-line arguments
WORK_DIR="."
CLEAN=false
REBUILD=false
PACKAGE=false
SUDO=False
while [[ "$#" -gt 0 ]]; do
  case "$1" in
    --dir)
      if [[ "$#" -lt 2 ]]; then
        echo "Missing value for --dir"
        exit 1
      fi

      WORK_DIR="$2"
      shift 2
      ;;
    --clean)
      CLEAN=true
      shift
      ;;
    --rebuild)
      REBUILD=true
      shift
      ;;
    --package)
      PACKAGE=true
      shift
      ;;
    *)
      echo "Unknown argument: $1"
      exit 1
      ;;
  esac
done

# Check if sudo is available
if command -v sudo >/dev/null 2>&1; then
  SUDO=True
fi

# Validate mutually exclusive options
if [[ "$CLEAN" == "true" && "$REBUILD" == "true" ]]; then
  echo "Cannot specify both --clean and --rebuild"
  exit 1
fi

# Initialize work directory
pushd "$WORK_DIR" >/dev/null
if [[ "$REBUILD" == "true" ]]; then
  rm -rf build
fi

# Install dependencies with Conan and configure the build with CMake
BUILD_ARGS=(
  --preset
  conan-release
)
if [[ "$REBUILD" == "true" ]] || [[ ! -f build/Release/CMakeCache.txt ]]; then
  conan install . --build=missing \
    -c tools.system.package_manager:mode=install \
    -c tools.system.package_manager:sudo="$SUDO"
  cmake -G Ninja "${BUILD_ARGS[@]}"
fi

# Build the project with CMake
if [[ "$CLEAN" == "true" ]]; then
  BUILD_ARGS+=(--clean-first)
fi

if [[ "$PACKAGE" == "true" ]]; then
  if [[ -f build/Release/CPackConfig.cmake ]]; then
    BUILD_ARGS+=(--target package)
  else
    echo "Package target not available, skipping packaging."
  fi
fi

cmake --build "${BUILD_ARGS[@]}"

# Return to the original directory
popd >/dev/null
