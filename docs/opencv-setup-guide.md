# OpenCV的编译安装

## 前提条件
1. Ubuntu系统 x86架构
2. 龙芯交叉编译器loongson-gnu-toolchain-8.3
3. 从OpenCV的[releases网站](https://opencv.org/releases/)下载最新版本的源码，并解压到工作目录。

## 操作步骤（Ubuntu系统下进行）


### 1. 构建前准备
在OpenCV源码目录外创建一个单独的构建目录
```bash
mkdir build
cd build
```

检查交叉编译器是否可以正常运行（无法运行的话，需要在环境变量中添加编译器路径）
```bash
loongarch64-linux-gnu-gcc -v
```
交叉编编译器具体名字因版本不同而不同，需要读者自行判断

### 2. 配置编译参数
使用cmake-gui图形界面配置编译参数
```bash
cmake-gui
```
（如果没有弹出cmake-gui窗口，可以通过`sudo apt-get install cmake-gui`命令安装）

窗口上方分别配置OpenCV的源代码目录和构建目录

点击左下角的`Configure`按钮，再弹出窗口中选中`Specify options for cross-compiling`，然后依次填入：
- `Linux`
- `1.0`
- `loongarch64`
- `[交叉编译器gcc]`
- `[交叉编译器g++]`
- `[交叉编译器gfortran]`

Target ROOT是编译好的二进制文件目录，可以自行选择。

点击`Configure`按钮，等待生成配置文件

在上方列表中查找并勾选一些常用的组件：
`BUILD_JPEG`
`BUILD_OPENJPEG`
`BUILD_PNG`
`WITH_JPEG`
`WITH_OPENJPEG`

关闭一些不支持的组件，加快编译速度：
`BUILD_JAVA`
`BUILD_opencv_js`
`BUILD_PROTOBUF`
`WITH_PROTOBUF`
`opencl相关`

设置静态编译：
`BUILD_SHARE_LIBS`

配置CMAKE_INSTALL_PREFIX，这是为OpenCV的安装目录，可以自行选择，最后会在编译板载程序时引用其中的库。

禁用LSX向量化指令集，因为龙芯的LSX指令集不支持OpenCV的编译，会导致编译失败。
- PNG_LOONGARCH_LSX：`off`
- CPU_CASELINE： `留空`
- CPU_DISPATCH： `留空`

点击左下角 `Configure` 按钮，再点击 `Generate` 按钮，生成Makefile。

参考配置结果如下：
```cmake
General configuration for OpenCV 4.10.0 =====================================
  Version control:               unknown

  Platform:
    Timestamp:                   2025-01-11T07:04:47Z
    Host:                        Linux 6.8.0-44-generic x86_64
    Target:                      Linux 1.0 loongarch64
    CMake:                       3.28.3
    CMake generator:             Unix Makefiles
    CMake build tool:            /usr/bin/gmake
    Configuration:               Release

  CPU/HW features:
    Baseline:

  C/C++:
    Built as dynamic libs?:      NO
    C++ standard:                11
    C++ Compiler:                /usr/local/loongson-gnu-toolchain-8.3/bin/loongarch64-linux-gnu-g++  (ver 8.3.0)
    C++ flags (Release):         -fsigned-char -W -Wall -Wreturn-type -Wnon-virtual-dtor -Waddress -Wsequence-point -Wformat -Wformat-security -Wmissing-declarations -Wundef -Winit-self -Wpointer-arith -Wshadow -Wsign-promo -Wuninitialized -Wsuggest-override -Wno-delete-non-virtual-dtor -Wno-comment -Wimplicit-fallthrough=3 -Wno-strict-overflow -fdiagnostics-show-option -pthread -fomit-frame-pointer -ffunction-sections -fdata-sections  -fvisibility=hidden -fvisibility-inlines-hidden -O3 -DNDEBUG  -DNDEBUG
    C++ flags (Debug):           -fsigned-char -W -Wall -Wreturn-type -Wnon-virtual-dtor -Waddress -Wsequence-point -Wformat -Wformat-security -Wmissing-declarations -Wundef -Winit-self -Wpointer-arith -Wshadow -Wsign-promo -Wuninitialized -Wsuggest-override -Wno-delete-non-virtual-dtor -Wno-comment -Wimplicit-fallthrough=3 -Wno-strict-overflow -fdiagnostics-show-option -pthread -fomit-frame-pointer -ffunction-sections -fdata-sections  -fvisibility=hidden -fvisibility-inlines-hidden -g  -O0 -DDEBUG -D_DEBUG
    C Compiler:                  /usr/local/loongson-gnu-toolchain-8.3/bin/loongarch64-linux-gnu-gcc
    C flags (Release):           -fsigned-char -W -Wall -Wreturn-type -Waddress -Wsequence-point -Wformat -Wformat-security -Wmissing-declarations -Wmissing-prototypes -Wstrict-prototypes -Wundef -Winit-self -Wpointer-arith -Wshadow -Wuninitialized -Wno-comment -Wimplicit-fallthrough=3 -Wno-strict-overflow -fdiagnostics-show-option -pthread -fomit-frame-pointer -ffunction-sections -fdata-sections  -fvisibility=hidden -O3 -DNDEBUG  -DNDEBUG
    C flags (Debug):             -fsigned-char -W -Wall -Wreturn-type -Waddress -Wsequence-point -Wformat -Wformat-security -Wmissing-declarations -Wmissing-prototypes -Wstrict-prototypes -Wundef -Winit-self -Wpointer-arith -Wshadow -Wuninitialized -Wno-comment -Wimplicit-fallthrough=3 -Wno-strict-overflow -fdiagnostics-show-option -pthread -fomit-frame-pointer -ffunction-sections -fdata-sections  -fvisibility=hidden -g  -O0 -DDEBUG -D_DEBUG
    Linker flags (Release):      -Wl,--gc-sections -Wl,--as-needed -Wl,--no-undefined  
    Linker flags (Debug):        -Wl,--gc-sections -Wl,--as-needed -Wl,--no-undefined  
    ccache:                      NO
    Precompiled headers:         NO
    Extra dependencies:          dl m pthread rt
    3rdparty dependencies:       ade libjpeg-turbo libwebp libpng libtiff libopenjp2 zlib

  OpenCV modules:
    To be built:                 calib3d core dnn features2d flann gapi highgui imgcodecs imgproc ml objdetect photo stitching ts video videoio
    Disabled:                    java_bindings_generator js_bindings_generator world
    Disabled by dependency:      -
    Unavailable:                 java python2 python3
    Applications:                tests perf_tests apps
    Documentation:               NO
    Non-free algorithms:         NO

  GUI:                           NONE
    GTK+:                        NO

  Media I/O: 
    ZLib:                        zlib (ver 1.3.1)
    JPEG:                        build-libjpeg-turbo (ver 3.0.3-70)
      SIMD Support Request:      YES
      SIMD Support:              NO
    WEBP:                        build (ver encoder: 0x020f)
    PNG:                         build (ver 1.6.43)
    TIFF:                        build (ver 42 - 4.6.0)
    JPEG 2000:                   build (ver 2.5.0)
    HDR:                         YES
    SUNRASTER:                   YES
    PXM:                         YES
    PFM:                         YES

  Video I/O:
    DC1394:                      NO
    FFMPEG:                      NO
      avcodec:                   NO
      avformat:                  NO
      avutil:                    NO
      swscale:                   NO
      avresample:                NO
    GStreamer:                   NO
    v4l/v4l2:                    YES (linux/videodev2.h)

  Parallel framework:            pthreads

  Trace:                         YES (built-in)

  Other third-party libraries:
    Lapack:                      NO
    Custom HAL:                  NO
    Flatbuffers:                 builtin/3rdparty (23.5.9)

  OpenCL:                        YES (no extra features)
    Include path:                /home/txsdx/WorkSpace/library/opencv-4.10.0/3rdparty/include/opencl/1.2
    Link libraries:              Dynamic load

  Python (for build):            /usr/bin/python3

  Install to:                    /home/txsdx/WorkSpace/library/install
-----------------------------------------------------------------
```
### 3. 编译OpenCV
运行以下命令开始编译：
```bash
make -j$(nproc) install
```
`-j$(nproc)`选项会根据系统的CPU核心数进行并行编译，加快编译速度。


### 4. 在项目中引用OpenCV
在项目的CMakeLists.txt文件中添加以下内容：

选择交叉编译器，并启用静态编译，链接opencv库
```cmake
set(CMAKE_C_COMPILER loongarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER loongarch64-linux-gnu-g++)
set(CMAKE_EXE_LINKER_FLAGS "-static")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS "-O3")

set(OpenCV_DIR /home/txsdx/WorkSpace/library/install/lib/cmake/opencv4)
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE ${OpenCV_LIBS})
```
随后编译项目即可。

生成可执行文件大概8.7MB

