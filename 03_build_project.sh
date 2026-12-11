#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT="$ROOT/project"
BUILD="$ROOT/build/project"
OPENCV_INSTALL="$ROOT/install/opencv-4.10.0"
TOOLCHAIN_FILE="$ROOT/toolchain/loongarch64-toolchain.cmake"
OUTPUT="$ROOT/output"
OUTPUT_BINARY="$OUTPUT/smartcar"
JOBS="${JOBS:-$(nproc)}"

if [ ! -f "$PROJECT/CMakeLists.txt" ]; then
    echo "错误：找不到 project/CMakeLists.txt。"
    exit 1
fi

if [ ! -f "$PROJECT/main.cpp" ]; then
    echo "错误：找不到 project/main.cpp。"
    exit 1
fi

# 当前板端没有 calib3d。默认 ImgProcess 路径不使用相机标定；如果以后
# 取消 calibration.yaml 构造函数的注释，必须先给板端部署匹配的 calib3d。
if awk '!/^[[:space:]]*\/\// && /calibration\.yaml/ { found=1 } END { exit !found }' \
    "$PROJECT/main.cpp"; then
    echo "错误：检测到已启用 calibration.yaml 图像标定。"
    echo "当前单文件方案只面向板端现有的 core/imgproc/imgcodecs/videoio。"
    echo "请保持默认 ImgProcess 构造方式，或先在板端安装匹配的 calib3d。"
    exit 1
fi

python3 "$ROOT/tests/test_package_contract.py" --static-only

OPENCV_CONFIG="$(find "$OPENCV_INSTALL" -name OpenCVConfig.cmake -print -quit 2>/dev/null || true)"
if [ -z "$OPENCV_CONFIG" ]; then
    echo "尚未发现 OpenCV 4.10 编译结果，先自动编译 OpenCV 4.10。"
    "$ROOT/02_build_opencv410.sh"
    OPENCV_CONFIG="$(find "$OPENCV_INSTALL" -name OpenCVConfig.cmake -print -quit)"
fi
OPENCV_DIR="$(dirname "$OPENCV_CONFIG")"

TOOLCHAIN_ROOT="$(find "$ROOT/toolchain" -maxdepth 1 -type d -name 'loongson-gnu-toolchain-*' -print -quit)"
if [ -z "$TOOLCHAIN_ROOT" ]; then
    echo "错误：找不到 LoongArch 交叉编译工具链目录。"
    exit 1
fi

READELF="$TOOLCHAIN_ROOT/bin/loongarch64-linux-gnu-readelf"
STRIP="$TOOLCHAIN_ROOT/bin/loongarch64-linux-gnu-strip"

if [ ! -x "$READELF" ] || [ ! -x "$STRIP" ]; then
    echo "错误：工具链缺少 readelf 或 strip。"
    exit 1
fi

rm -rf "$BUILD" "$OUTPUT"
mkdir -p "$BUILD" "$OUTPUT"

cmake -S "$PROJECT" -B "$BUILD" \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN_FILE" \
    -DCMAKE_BUILD_TYPE=Release \
    -DOpenCV_DIR="$OPENCV_DIR"

cmake --build "$BUILD" --parallel "$JOBS"

BUILT_BINARY="$BUILD/bin/smartcar"
if [ ! -x "$BUILT_BINARY" ]; then
    BUILT_BINARY="$(find "$BUILD" -type f -name smartcar -perm -111 -print -quit)"
fi

if [ -z "${BUILT_BINARY:-}" ] || [ ! -x "$BUILT_BINARY" ]; then
    echo "错误：编译结束后没有找到名为 smartcar 的可执行文件。"
    exit 1
fi

if ! file "$BUILT_BINARY" | grep -qi 'LoongArch'; then
    echo "错误：生成的 smartcar 不是 LoongArch 可执行文件："
    file "$BUILT_BINARY"
    exit 1
fi

DYNAMIC_INFO="$($READELF -d "$BUILT_BINARY")"
PROGRAM_INFO="$($READELF -l "$BUILT_BINARY")"

if ! echo "$PROGRAM_INFO" | grep -Fq '/lib64/ld.so.1'; then
    echo "错误：生成程序的动态加载器不是板端要求的 /lib64/ld.so.1。"
    echo "$PROGRAM_INFO" | grep -i 'interpreter' || true
    exit 1
fi

if echo "$DYNAMIC_INFO" | grep -q 'libopencv_.*\.so\.413'; then
    echo "错误：生成的程序仍然链接 OpenCV 4.13。"
    echo "$DYNAMIC_INFO" | grep 'libopencv_' || true
    exit 1
fi

if ! echo "$DYNAMIC_INFO" | grep -Eq 'libopencv_[^]]+\.so\.410'; then
    echo "错误：没有检测到 OpenCV 4.10（.so.410）动态库依赖。"
    echo "$DYNAMIC_INFO" | grep 'NEEDED' || true
    exit 1
fi

if echo "$DYNAMIC_INFO" | grep -Eq '\((RPATH|RUNPATH)\)'; then
    echo "错误：最终二进制中残留了虚拟机 RPATH/RUNPATH。"
    echo "$DYNAMIC_INFO" | grep -E '\((RPATH|RUNPATH)\)' || true
    exit 1
fi

UNEXPECTED_OPENCV="$(echo "$DYNAMIC_INFO" \
    | grep 'NEEDED' \
    | sed -n 's/.*\[\(libopencv_[^]]*\)\].*/\1/p' \
    | grep -Ev '^libopencv_(core|imgproc|imgcodecs|videoio)\.so\.410$' || true)"

if [ -n "$UNEXPECTED_OPENCV" ]; then
    echo "错误：程序链接了不需要的 OpenCV 模块："
    echo "$UNEXPECTED_OPENCV"
    exit 1
fi

for required_lib in \
    libopencv_core.so.410 \
    libopencv_imgproc.so.410 \
    libopencv_imgcodecs.so.410 \
    libopencv_videoio.so.410; do
    if ! echo "$DYNAMIC_INFO" | grep -q "Shared library: \[$required_lib\]"; then
        echo "错误：缺少必需动态库依赖 $required_lib"
        exit 1
    fi
done

install -m 0755 "$BUILT_BINARY" "$OUTPUT_BINARY"
"$STRIP" --strip-unneeded "$OUTPUT_BINARY"

if ! file "$OUTPUT_BINARY" | grep -qi 'LoongArch'; then
    echo "错误：最终输出文件不是 LoongArch 可执行文件。"
    exit 1
fi

ENTRY_COUNT="$(find "$OUTPUT" -mindepth 1 -maxdepth 1 | wc -l)"
FILE_COUNT="$(find "$OUTPUT" -mindepth 1 -maxdepth 1 -type f | wc -l)"

if [ "$ENTRY_COUNT" -ne 1 ] || [ "$FILE_COUNT" -ne 1 ]; then
    echo "错误：output 目录不是只包含一个文件。"
    find "$OUTPUT" -mindepth 1 -maxdepth 2 -print
    exit 1
fi

python3 "$ROOT/tests/test_package_contract.py"

echo
echo "============================================================"
echo "编译成功"
echo "============================================================"
echo "最终只输出一个文件："
echo "$OUTPUT_BINARY"
file "$OUTPUT_BINARY"
echo
echo "将这个 smartcar 文件直接拖入小车，添加执行权限后运行："
echo "chmod +x smartcar"
echo "./smartcar"
