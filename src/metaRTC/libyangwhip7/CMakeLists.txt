cmake_minimum_required(VERSION 3.5)
project(libyangwhip7)
add_definitions(-D__STDC_FORMAT_MACROS)


set(CMAKE_BUILD_TYPE "RELEASE")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -std=gnu11")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -std=gnu++11")
set(HOME_BASE "../")

# 头文件目录
include_directories(${HOME_BASE}/include)
include_directories(./src)

# 发现目录下的源文件


aux_source_directory(./src/yangwhip DIR_SRCS)




include(utils.cmake)
# 排除不参与编译的文件


add_library(yangwhip7 ${DIR_SRCS})

# 输出到主项目 lib 目录
set_target_properties(yangwhip7 PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib
)

