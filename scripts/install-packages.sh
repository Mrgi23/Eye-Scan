#!/usr/bin/env bash

set -euo pipefail

# Check if sudo is available
if command -v sudo >/dev/null 2>&1; then
  SUDO=sudo
else
  SUDO=
fi

# Collect required packages for installation
PACKAGES="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)/packages.list"

# Update and install required packages
$SUDO apt-get update
xargs -r -a "$PACKAGES" $SUDO apt-get install -y

# Install Conan using pipx
pipx ensurepath
if ! command -v conan >/dev/null 2>&1; then
  pipx install conan
else
  pipx install conan --force
fi
export PATH="$HOME/.local/bin:$PATH"

# Configure Conan profiles and remotes
conan profile detect --force
conan remote add conancenter https://center2.conan.io --force
conan remote add artifactory https://conan.mrgi23.com/artifactory/api/conan/Conan-Index --force
