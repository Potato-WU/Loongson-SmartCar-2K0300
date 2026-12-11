cmake_minimum_required(VERSION 3.10)

project(smartcar LANGUAGES C CXX)

# 设置 C/C++ 标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 输出详细的编译命令，出错时方便检查
set(CMAKE_VERBOSE_MAKEFILE ON)

# 禁止把虚拟机中的 OpenCV 安装路径写入最终二进制
set(CMAKE_SKIP_RPATH TRUE)

# 将每个函数和数据放入独立 section；链接时丢弃当前运行路径未使用的
# 标定代码，从而不把板端没有安装的 calib3d 带入 NEEDED 列表。
add_compile_options(-ffunction-sections -fdata-sections)
set(CMAKE_EXE_LINKER_FLAGS
    "${CMAKE_EXE_LINKER_FLAGS} -Wl,--as-needed -Wl,--gc-sections")

# 查找脚本指定的 OpenCV 4.10
find_package(OpenCV 4.10 REQUIRED COMPONENTS core imgproc imgcodecs videoio)

# 检查是否确实使用 OpenCV 4.10
if(NOT OpenCV_VERSION VERSION_GREATER_EQUAL "4.10.0"
   OR NOT OpenCV_VERSION VERSION_LESS "4.11.0")
    message(FATAL_ERROR
        "OpenCV版本错误！当前找到的是 ${OpenCV_VERSION}，要求使用4.10.x")
endif()

message(STATUS "========================================")
message(STATUS "OpenCV版本：${OpenCV_VERSION}")
message(STATUS "OpenCV目录：${OpenCV_DIR}")
message(STATUS "OpenCV头文件：${OpenCV_INCLUDE_DIRS}")
message(STATUS "========================================")

# 自动寻找project目录及其子目录中的全部源码
file(GLOB_RECURSE SMARTCAR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.c"
)

# 检查是否找到了源码
if(NOT SMARTCAR_SOURCES)
    message(FATAL_ERROR "project目录中没有找到.cpp或.c源码文件")
endif()

message(STATUS "准备编译的源码：")
foreach(SOURCE_FILE ${SMARTCAR_SOURCES})
    message(STATUS "  ${SOURCE_FILE}")
endforeach()

# 生成名为smartcar的二进制程序
add_executable(smartcar ${SMARTCAR_SOURCES})

# 添加当前工程和OpenCV的头文件目录
target_include_directories(smartcar PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    ${OpenCV_INCLUDE_DIRS}
)

# 链接OpenCV以及Linux常用库
target_link_libraries(smartcar PRIVATE
    ${OpenCV_LIBS}
    pthread
    dl
    m
)

# 将最终程序输出到build/project/bin目录
set_target_properties(smartcar PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
