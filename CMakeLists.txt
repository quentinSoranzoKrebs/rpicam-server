cmake_minimum_required(VERSION 3.10)
set(CMAKE_CXX_COMPILER "/usr/bin/clang++")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=armv8-a+crc+simd -mtune=cortex-a53 \
    -ffast-math -funroll-loops -fomit-frame-pointer")
project( Webrtcexample )

ADD_DEFINITIONS(-DWEBRTC_POSIX=1)
ADD_DEFINITIONS(-D__STDC_CONSTANT_MACROS=1)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBCAMERA REQUIRED libcamera)

include_directories(
    ${CMAKE_SOURCE_DIR}/IXWebSocket
    ${CMAKE_SOURCE_DIR}/webrtc-checkout/src
    ${CMAKE_SOURCE_DIR}/webrtc-checkout/src/third_party/abseil-cpp
    ${CMAKE_SOURCE_DIR}/webrtc-checkout/src/third_party/libyuv/include
    ${LIBCAMERA_INCLUDE_DIRS}
)

set(
  TARGETS
    dummy_audio_device.cpp
    frame_manipulation_example_main.cpp
    libcamera_device.cpp
    event_loop.cpp
)

add_executable( frame_manipulation_example ${TARGETS} )

target_link_libraries(frame_manipulation_example
    ${CMAKE_SOURCE_DIR}/IXWebSocket/build/libixwebsocket.a
    /usr/lib/aarch64-linux-gnu/libz.a
    ${CMAKE_SOURCE_DIR}/jsoncpp/build/lib/libjsoncpp.a

    ${CMAKE_SOURCE_DIR}/webrtc-checkout/src/out/arm64/obj/libwebrtc.a
    
    camera                  # ← direct, like simple-cam does
    camera-base             # ← direct
    event
    event_pthreads

)
