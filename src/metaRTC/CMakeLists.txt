cmake_minimum_required(VERSION 3.10)
project(metaRTC_libs)

message(STATUS "==== 进入 metaRTC CMakeLists.txt ====")

# 可选：通过变量控制目标平台
option(TARGET_ANDROID "Build for Android" OFF)

# 添加子库
add_subdirectory(libmetartccore7)
add_subdirectory(libyangwhip7)
add_subdirectory(libmetartc7)

# 可选：可在这里根据TARGET_ANDROID传递参数给子库
# 例如：
# if(TARGET_ANDROID)
#   set(ANDROID_OPTION ON)
# else()
#   set(ANDROID_OPTION OFF)
# endif()
# add_subdirectory(libmetartccore7 EXCLUDE_FROM_ALL)
# ...

# 这样在主项目中只需add_subdirectory(metaRTC)即可统一管理和构建所有依赖库。 