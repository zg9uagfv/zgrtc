#!/bin/bash

# 脚本功能：完整构建项目，包括初始化submodules、构建第三方依赖库和主项目
# 使用方法：
#   ./scripts/build_all.sh                           - 显示帮助信息
#   ./scripts/build_all.sh --build                   - 完整构建流程（默认x86_64架构）
#   ./scripts/build_all.sh --build --arch aarch64    - 完整构建流程（aarch64架构）
#   ./scripts/build_all.sh --build --arch x86_64     - 完整构建流程（x86_64架构）
#   ./scripts/build_all.sh --deps-only               - 只构建第三方依赖库（默认x86_64架构）
#   ./scripts/build_all.sh --deps-only --arch aarch64 - 只构建第三方依赖库（aarch64架构）
#   ./scripts/build_all.sh --skip-deps               - 跳过依赖库构建，直接构建主项目
#   ./scripts/build_all.sh --clean                   - 清理所有构建文件
#   ./scripts/build_all.sh --build --arch aarch64 \
#     --cross-prefix /path/to/toolchain/bin/aarch64-linux-gnu- \
#     --host aarch64-linux-gnu                         - 使用自定义交叉编译参数构建

set -e  # 遇到错误时停止执行

# 显示帮助信息
show_help() {
  echo "脚本功能：完整构建项目，包括初始化submodules、构建第三方依赖库和主项目"
  echo "使用方法："
  echo "  ./scripts/build_all.sh                           - 显示帮助信息"
  echo "  ./scripts/build_all.sh --build                   - 完整构建流程（默认x86_64架构）"
  echo "  ./scripts/build_all.sh --build --arch aarch64    - 完整构建流程（aarch64架构）"
  echo "  ./scripts/build_all.sh --build --arch x86_64     - 完整构建流程（x86_64架构）"
  echo "  ./scripts/build_all.sh --deps-only               - 只构建第三方依赖库（默认x86_64架构）"
  echo "  ./scripts/build_all.sh --deps-only --arch aarch64 - 只构建第三方依赖库（aarch64架构）"
  echo "  ./scripts/build_all.sh --skip-deps               - 跳过依赖库构建，直接构建主项目"
  echo "  ./scripts/build_all.sh --clean                   - 清理所有构建文件"
  echo "  ./scripts/build_all.sh --build --arch aarch64 \\\"
  echo "    --cross-prefix /path/to/toolchain/bin/aarch64-linux-gnu- \\\"
  echo "    --host aarch64-linux-gnu                         - 使用自定义交叉编译参数构建"
  echo ""
  echo "示例："
  echo "  ./scripts/build_all.sh --build --arch aarch64 \\\"
  echo "    --cross-prefix /Data/Projects/RK3588/firefly/firefly_rk3588_SDK_Linux/prebuilts/gcc/linux-x86/aarch64/gcc-arm-10.3-2021.07-x86_64-aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu- \\\"
  echo "    --host aarch64-none-linux-gnu"
}

# 如果没有提供参数，显示帮助信息并退出
if [ $# -eq 0 ]; then
  show_help
  exit 0
fi

# 获取当前脚本所在目录，然后获取项目根目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE_DIR="$(dirname "$SCRIPT_DIR")"
SCRIPTS_DIR="$BASE_DIR/scripts"
BUILD_DIR="$BASE_DIR/build"
INSTALLED_DIR="$BASE_DIR/installed"

# 解析命令行参数
DEPS_ONLY=false
SKIP_DEPS=false
CLEAN=false
BUILD=false
ARCH="x86_64"  # 默认架构

# 交叉编译参数
CROSS_PREFIX=""
HOST=""
USER_CROSS_PREFIX=""  # 用户输入的交叉编译前缀
USER_HOST=""          # 用户输入的host参数

# 处理命令行参数
while [[ $# -gt 0 ]]; do
  case $1 in
    --deps-only)
      DEPS_ONLY=true
      shift
      ;;
    --skip-deps)
      SKIP_DEPS=true
      shift
      ;;
    --clean)
      CLEAN=true
      shift
      ;;
    --build)
      BUILD=true
      shift
      ;;
    --arch)
      if [[ -n "$2" && "$2" != "--*" ]]; then
        ARCH="$2"
        shift 2
      else
        echo "错误：--arch 参数需要指定架构 (aarch64 或 x86_64)"
        echo "使用方法：./scripts/build_all.sh [--build|--deps-only|--skip-deps|--clean] [--arch aarch64|x86_64]"
        exit 1
      fi
      ;;
    --cross-prefix)
      if [[ -n "$2" && "$2" != "--*" ]]; then
        USER_CROSS_PREFIX="$2"
        shift 2
      else
        echo "错误：--cross-prefix 参数需要指定交叉编译前缀路径"
        echo "示例：--cross-prefix /path/to/toolchain/bin/aarch64-linux-gnu-"
        exit 1
      fi
      ;;
    --host)
      if [[ -n "$2" && "$2" != "--*" ]]; then
        USER_HOST="$2"
        shift 2
      else
        echo "错误：--host 参数需要指定host值"
        echo "示例：--host aarch64-linux-gnu"
        exit 1
      fi
      ;;
    -h|--help)
      show_help
      exit 0
      ;;
    *)
      echo "错误：未知参数 $1"
      show_help
      exit 1
      ;;
  esac
done

# 如果没有指定 --build、--deps-only、--skip-deps 或 --clean，则显示帮助信息
if [ "$BUILD" = false ] && [ "$DEPS_ONLY" = false ] && [ "$SKIP_DEPS" = false ] && [ "$CLEAN" = false ]; then
  echo "错误：必须指定 --build、--deps-only、--skip-deps 或 --clean 参数"
  show_help
  exit 1
fi

# 根据架构设置交叉编译参数
if [ "$ARCH" = "aarch64" ]; then
  # 检查是否提供了交叉编译参数
  if [ -z "$USER_CROSS_PREFIX" ] || [ -z "$USER_HOST" ]; then
    echo "错误：当使用aarch64架构时，必须提供 --cross-prefix 和 --host 参数"
    echo "使用方法：./scripts/build_all.sh --build --arch aarch64 \\\"
    echo "  --cross-prefix /path/to/toolchain/bin/aarch64-linux-gnu- \\\"
    echo "  --host aarch64-linux-gnu"
    echo ""
    echo "示例："
    echo "  ./scripts/build_all.sh --build --arch aarch64 \\"
    echo "    --cross-prefix /Data/Projects/RK3588/firefly/firefly_rk3588_SDK_Linux/prebuilts/gcc/linux-x86/aarch64/gcc-arm-10.3-2021.07-x86_64-aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu- \\"
    echo "    --host aarch64-none-linux-gnu"
    exit 1
  fi
  
  # 使用用户输入的交叉编译参数
  CROSS_PREFIX="$USER_CROSS_PREFIX"
  HOST="$USER_HOST"
  echo "使用aarch64交叉编译配置"
  echo "  CROSS_PREFIX: $CROSS_PREFIX"
  echo "  HOST: $HOST"
elif [ "$ARCH" = "x86_64" ]; then
  # x86_64不需要交叉编译参数
  unset CC CXX
  echo "使用x86_64本地编译配置"
else
  echo "错误：不支持的架构 $ARCH"
  echo "支持的架构：aarch64, x86_64"
  exit 1
fi

# 清理操作
if [ "$CLEAN" = true ]; then
  echo "清理所有构建文件..."
  # 清理构建目录
  if [ -d "$BUILD_DIR" ]; then
    rm -rf "$BUILD_DIR"
    echo "  已删除构建目录 $BUILD_DIR"
  fi
  
  # 清理installed目录
  if [ -d "$INSTALLED_DIR" ]; then
    rm -rf "$INSTALLED_DIR"/*
    echo "  已清空installed目录 $INSTALLED_DIR"
  fi
  
  # 清理第三方库解压目录
  if [ -f "$SCRIPTS_DIR/build_3rd.sh" ]; then
    "$SCRIPTS_DIR/build_3rd.sh" clean
  fi
  
  echo "清理完成！"
  exit 0
fi

# 初始化submodules
if [ "$DEPS_ONLY" = true ] || [ "$SKIP_DEPS" = false ]; then
  echo "初始化submodules..."
  # 检查是否存在.git目录
  if [ -d "$BASE_DIR/.git" ]; then
    git submodule update --init --recursive
  else
    echo "警告：未检测到.git目录，跳过submodule初始化"
  fi
  
  # 如果只构建依赖库，则退出
  if [ "$DEPS_ONLY" = true ]; then
    echo "第三方依赖库构建完成！"
    exit 0
  fi
fi

# 构建第三方依赖库
if [ "$DEPS_ONLY" = true ] || [ "$SKIP_DEPS" = false ]; then
  echo "构建第三方依赖库..."
  if [ -f "$SCRIPTS_DIR/build_3rd.sh" ]; then
    # 根据架构传递相应参数
    if [ "$ARCH" = "aarch64" ]; then
      "$SCRIPTS_DIR/build_3rd.sh" install "$CROSS_PREFIX" "$HOST"
    else
      "$SCRIPTS_DIR/build_3rd.sh" install
    fi
  else
    echo "错误：未找到 $SCRIPTS_DIR/build_3rd.sh 脚本"
    exit 1
  fi
  
  # 如果只构建依赖库，则退出
  if [ "$DEPS_ONLY" = true ]; then
    echo "第三方依赖库构建完成！"
    exit 0
  fi
fi

# 构建主项目
if [ "$BUILD" = true ] || [ "$SKIP_DEPS" = true ]; then
  echo "构建主项目..."
  # 创建构建目录
  mkdir -p "$BUILD_DIR"
  cd "$BUILD_DIR"

  # 根据架构运行不同的CMake配置
  if [ "$ARCH" = "aarch64" ]; then
    # aarch64交叉编译配置
    echo "使用aarch64交叉编译配置主项目..."
    cmake .. \
      -DCMAKE_SYSTEM_NAME=Linux \
      -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
      -DCMAKE_C_COMPILER=${CROSS_PREFIX}gcc \
      -DCMAKE_CXX_COMPILER=${CROSS_PREFIX}g++ \
      -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
      -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
      -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
      -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY
#-DCMAKE_TOOLCHAIN_FILE=../src/metaRTC/cmake_aarch64.cmake \
  else
    # x86_64本地编译配置
	unset CC CXX
    echo "使用x86_64本地编译配置主项目..."
    cmake .. -DCMAKE_SYSTEM_PROCESSOR=X86_64
  fi

  # 编译项目
  make -j$(nproc)

  # 安装项目（复制可执行文件到installed/bin目录）
  make install

  echo "主项目构建完成！"
  echo "可执行文件位于: $BUILD_DIR/hs_webrtc_exe"
fi