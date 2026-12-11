#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TC_DIR="$(find "$ROOT/toolchain" -maxdepth 1 -type d -name 'loongson-gnu-toolchain-*' | head -n1)"
GCC="$TC_DIR/bin/loongarch64-linux-gnu-gcc"

missing=0
for cmd in cmake make unzip tar xz python3; do
  if ! command -v "$cmd" >/dev/null 2>&1; then
    echo "[缺少] $cmd"
    missing=1
  else
    echo "[正常] $cmd -> $(command -v "$cmd")"
  fi
done

if [ ! -x "$GCC" ]; then
  echo "[错误] 找不到交叉编译器：$GCC"
  missing=1
else
  echo "[正常] 交叉编译器：$($GCC --version | head -n1)"
  echo "[正常] sysroot：$($GCC -print-sysroot)"
fi

if [ ! -f "$ROOT/opencv/opencv-4.10.0/CMakeLists.txt" ]; then
  echo "[错误] OpenCV 4.10.0 源码不完整"
  missing=1
else
  echo "[正常] OpenCV 4.10.0 源码"
fi

if [ "$missing" -ne 0 ]; then
  echo
  echo "Ubuntu/Debian 可执行："
  echo "sudo apt update && sudo apt install -y build-essential cmake unzip xz-utils pkg-config python3"
  exit 1
fi

echo
echo "环境检查通过。"
