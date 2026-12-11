cmake_minimum_required(VERSION 3.10)

project(smartcar_env_selftest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_SKIP_RPATH TRUE)

find_package(Threads REQUIRED)
find_package(OpenCV 4.10 REQUIRED COMPONENTS core imgproc)

add_executable(smartcar_env_selftest
    main.cpp
    selftest_core.cpp
)

target_include_directories(smartcar_env_selftest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(CMAKE_HOST_WIN32 AND CMAKE_CROSSCOMPILING)
    target_include_directories(smartcar_env_selftest BEFORE PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../../toolchain/compat
    )
endif()

target_compile_options(smartcar_env_selftest PRIVATE
    -Wall
    -Wextra
    -Werror
)

target_link_options(smartcar_env_selftest PRIVATE
    "-Wl,--as-needed"
)

target_link_libraries(smartcar_env_selftest PRIVATE
    opencv_core
    opencv_imgproc
    Threads::Threads
    ${CMAKE_DL_LIBS}
)
