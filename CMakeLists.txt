cmake_minimum_required(VERSION 3.10)
project(hs_webrtc_exe)

# 设置第三方依赖库路径
set(THIRD_PARTY_DIR ${CMAKE_SOURCE_DIR}/3rd)
set(DEPS_INSTALL_DIR ${CMAKE_SOURCE_DIR}/installed)

# 检查并构建第三方依赖库
option(BUILD_DEPS "Build third-party dependencies" OFF)
if(BUILD_DEPS)
    message(STATUS "检查第三方依赖库...")
    
    # 检查submodules是否存在
    if(NOT EXISTS ${THIRD_PARTY_DIR}/x264)
        message(FATAL_ERROR "x264 submodule不存在，请运行: ./scripts/init_submodules.sh")
    endif()
    
    if(NOT EXISTS ${THIRD_PARTY_DIR}/openh264)
        message(FATAL_ERROR "OpenH264 submodule不存在，请运行: ./scripts/init_submodules.sh")
    endif()
    
    if(NOT EXISTS ${THIRD_PARTY_DIR}/libyuv)
        message(FATAL_ERROR "libyuv submodule不存在，请运行: ./scripts/init_submodules.sh")
    endif()
    
    # 检查依赖库是否已构建
    if(NOT EXISTS ${DEPS_INSTALL_DIR}/lib/libx264.a)
        message(FATAL_ERROR "第三方依赖库未构建，请运行: ./scripts/build_deps.sh")
    endif()
endif()

# 包含metaRTC子库，自动构建依赖库（必须放在最前，保证先生成库文件）
add_subdirectory(src/metaRTC)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
add_definitions(-D__STDC_FORMAT_MACROS)

# 编译参数（可根据需要调整优化等级）
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0 -g -std=gnu11 ")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -g -std=gnu++11 ")

# 包含头文件目录
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/libjpeg-turbo
    ${CMAKE_SOURCE_DIR}/include/libyuv
    ${CMAKE_SOURCE_DIR}/include/yangcapture
    ${CMAKE_SOURCE_DIR}/include/yangdecoder
    ${CMAKE_SOURCE_DIR}/include/yangencoder
    ${CMAKE_SOURCE_DIR}/include/yangjson
    ${CMAKE_SOURCE_DIR}/include/yangplayer
    ${CMAKE_SOURCE_DIR}/include/yangpush
    ${CMAKE_SOURCE_DIR}/include/yangrtc
    ${CMAKE_SOURCE_DIR}/include/yangssl
    ${CMAKE_SOURCE_DIR}/include/yangstream
    ${CMAKE_SOURCE_DIR}/include/yangutil
    ${CMAKE_SOURCE_DIR}/include/yangaudiodev
    ${CMAKE_SOURCE_DIR}/include/yangavutil
    ${CMAKE_SOURCE_DIR}/src/video
    ${CMAKE_SOURCE_DIR}/src/metaRTC/include
    ${CMAKE_SOURCE_DIR}/src/yangpush
    ${CMAKE_SOURCE_DIR}/src
)

# 源文件收集
set(SRC src/main.cpp)
file(GLOB VIDEO_SRC src/video/*.cpp)
file(GLOB YANGPUSH_SRC src/yangpush/*.cpp)
list(APPEND SRC ${VIDEO_SRC} ${YANGPUSH_SRC})

# 生成可执行文件
add_executable(hs_webrtc_exe ${SRC})

# 设置运行时库路径，方便动态库查找
set_target_properties(hs_webrtc_exe PROPERTIES
    BUILD_WITH_INSTALL_RPATH TRUE
    INSTALL_RPATH "${CMAKE_SOURCE_DIR}/installed/lib"
)
set_target_properties(hs_webrtc_exe PROPERTIES
    BUILD_WITH_INSTALL_RPATH TRUE
    INSTALL_RPATH "${CMAKE_SOURCE_DIR}/installed/lib64"
)

# 链接库目录
link_directories(${CMAKE_SOURCE_DIR}/installed/lib/)
link_directories(${CMAKE_SOURCE_DIR}/installed/lib64/)

# 包含头文件目录
include_directories(${CMAKE_SOURCE_DIR}/include)

# 链接静态/动态库
# 说明：以下依赖需提前安装（如未安装会链接失败）
# - speexdsp、opus、usrsctp、srtp2、openssl、alsa
# - 其余.a/.so为本项目或3rd目录下的静态库

# 根据架构设置openssl库路径
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
    set(OPENSSL_LIBRARY_PATH "${CMAKE_SOURCE_DIR}/installed/lib64/")
else()
    set(OPENSSL_LIBRARY_PATH "${CMAKE_SOURCE_DIR}/installed/lib/")
endif()

# 在target_link_libraries中使用X264_LIBRARY_PATH变量
target_link_libraries(hs_webrtc_exe
    yangwhip7
    metartc7
    metartccore7
    ${CMAKE_SOURCE_DIR}/installed/lib/libyuv.a
    ${OPENSSL_LIBRARY_PATH}/libssl.a
    ${OPENSSL_LIBRARY_PATH}/libcrypto.a
    ${CMAKE_SOURCE_DIR}/installed/lib/libspeexdsp.a
    ${CMAKE_SOURCE_DIR}/installed/lib/libopus.a
    ${CMAKE_SOURCE_DIR}/installed/lib/libusrsctp.a
    pthread
    dl
    ${CMAKE_SOURCE_DIR}/installed/lib/libasound.so
    ${CMAKE_SOURCE_DIR}/installed/lib/libx264.a
    ${CMAKE_SOURCE_DIR}/installed/lib/libsrtp2.a
    ${CMAKE_SOURCE_DIR}/installed/lib/libjpeg.a
    ${CMAKE_SOURCE_DIR}/installed/lib/libturbojpeg.a
)

# 可选：如需支持Debug/Release切换，可取消注释以下内容
# set(CMAKE_BUILD_TYPE Debug) # 或 Release 
install(TARGETS hs_webrtc_exe DESTINATION ${CMAKE_SOURCE_DIR}/installed/bin)