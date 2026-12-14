#!/bin/sh
# Build YT Grab from source and install it into ~/Library/Audio/Plug-Ins.
# Needs Xcode (or the Command Line Tools) and cmake.
set -e
cd "$(dirname "$0")"
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j "$(sysctl -n hw.ncpu)"
# Make macOS re-read the Audio Unit list so the DAW sees the new/updated AU.
killall -9 AudioComponentRegistrar 2>/dev/null || true
echo
echo "Installed YT Grab (AU + VST3). Rescan plug-ins in your DAW."
