#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$ROOT/opencv/opencv-4.10.0"
BUILD="$ROOT/build/opencv-4.10.0"
INSTALL="$ROOT/install/opencv-4.10.0"
TOOLCHAIN="$ROOT/toolchain/loongarch64-toolchain.cmake"
JOBS="${JOBS:-$(nproc)}"

"$ROOT/01_check_environment.sh"
mkdir -p "$BUILD" "$INSTALL"

cmake -S "$SRC" -B "$BUILD" \
  -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$INSTALL" \
  -DBUILD_LIST=core,imgproc,imgcodecs,videoio,calib3d \
  -DBUILD_SHARED_LIBS=ON \
  -DBUILD_TESTS=OFF \
  -DBUILD_PERF_TESTS=OFF \
  -DBUILD_EXAMPLES=OFF \
  -DBUILD_DOCS=OFF \
  -DBUILD_JAVA=OFF \
  -DBUILD_opencv_python2=OFF \
  -DBUILD_opencv_python3=OFF \
  -DBUILD_opencv_gapi=OFF \
  -DWITH_ADE=OFF \
  -DWITH_OPENCL=OFF \
  -DWITH_IPP=OFF \
  -DWITH_TBB=OFF \
  -DWITH_QT=OFF \
  -DWITH_GTK=OFF \
  -DWITH_FFMPEG=OFF \
  -DWITH_GSTREAMER=OFF \
  -DWITH_V4L=ON \
  -DOPENCV_GENERATE_PKGCONFIG=ON

cmake --build "$BUILD" --parallel "$JOBS"
cmake --install "$BUILD"

echo
echo "OpenCV 4.10 已安装到：$INSTALL"
find "$INSTALL" -name OpenCVConfig.cmake -print
