#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
rm -rf "$ROOT/build/project" "$ROOT/output"
mkdir -p "$ROOT/output"
echo "已清理小车工程编译结果；OpenCV 4.10 编译安装结果继续保留。"
