#!/bin/bash

# 脚本功能：解压并编译3rd目录下的所有第三方库
# 使用方法：
#   ./scripts/build_3rd.sh install [cross_prefix] [host]    - 从头开始安装（跳过已存在的目录）
#   ./scripts/build_3rd.sh reinstall [cross_prefix] [host]  - 重新安装（删除已存在的目录）
#   ./scripts/build_3rd.sh clean      - 清理所有解压的目录

set -e  # 遇到错误时停止执行

BASE_DIR=`pwd`
THIRD_PARTY_DIR="$BASE_DIR/3rd"
INSTALL_DIR="$BASE_DIR/installed"

# 解析命令行参数
ACTION="install"  # 默认操作
CROSS_PREFIX=""   # 交叉编译前缀，默认为空（本地编译）
HOST=""          # host参数，默认为空

if [ $# -gt 0 ]; then
  ACTION="$1"
  if [ $# -gt 1 ] && [ "$1" != "clean" ]; then
    CROSS_PREFIX="$2"
  fi
  if [ $# -gt 2 ] && [ "$1" != "clean" ]; then
    HOST="$3"
  fi
fi

# 根据是否提供交叉编译前缀设置工具链
if [ -n "$CROSS_PREFIX" ]; then
  # 如果提供了交叉编译前缀，则使用交叉编译工具
  CC="${CROSS_PREFIX}gcc"
  CXX="${CROSS_PREFIX}g++"
  STRIP="${CROSS_PREFIX}strip"
  LD="${CROSS_PREFIX}ld"
  AR="${CROSS_PREFIX}ar"
  AS="${CROSS_PREFIX}as"
  RANLIB="${CROSS_PREFIX}ranlib"
  
  # 设置环境变量供编译系统使用
  export CC CXX STRIP LD AR AS RANLIB
  
  echo "使用交叉编译工具链: $CROSS_PREFIX"
else
  # 否则使用默认工具链
  CC=gcc
  CXX=g++
  STRIP=strip
  LD=ld
  AS=as
  RANLIB=ranlib
  echo "使用本地工具链"
fi

# 显示host参数
if [ -n "$HOST" ]; then
  echo "使用host参数: $HOST"
fi

case "$ACTION" in
  install)
    echo "执行安装操作..."
    ;;
  reinstall)
    echo "执行重新安装操作..."
    ;;
  clean)
    echo "执行清理操作..."
    ;;
  *)
    echo "错误：未知的操作 $ACTION"
    echo "使用方法：./scripts/build_3rd.sh [install|reinstall|clean] [cross_prefix] [host]"
    exit 1
    ;;
esac

# 创建安装目录
mkdir -p "$INSTALL_DIR"

# 进入3rd目录
cd "$THIRD_PARTY_DIR"

# 如果是clean操作，删除所有解压的目录并退出
if [ "$ACTION" = "clean" ]; then
  echo "清理所有已解压的目录..."
  for archive in *.tar.gz; do
    # 获取目录名（去掉.tar.gz后缀）
    dir_name="${archive%.tar.gz}"
    
    # 删除目录（如果存在）
    if [ -d "$dir_name" ]; then
      echo "  删除目录 $dir_name..."
      rm -rf "$dir_name"
    fi
  done
  echo "清理完成！"
  exit 0
fi

# 如果是reinstall操作，删除所有已解压的目录
if [ "$ACTION" = "reinstall" ]; then
  echo "删除所有已解压的目录..."
  for archive in *.tar.gz; do
    # 获取目录名（去掉.tar.gz后缀）
    dir_name="${archive%.tar.gz}"
    
    # 删除目录（如果存在）
    if [ -d "$dir_name" ]; then
      echo "  删除目录 $dir_name..."
      rm -rf "$dir_name"
    fi
  done
fi

# 查找所有.tar.gz文件并处理
echo "开始处理所有第三方库..."
for archive in *.tar.gz; do
  # 获取目录名（去掉.tar.gz后缀）
  dir_name="${archive%.tar.gz}"
  
  echo "处理库: $dir_name"
  
  # 如果是install操作且目录已存在，则跳过
  if [ "$ACTION" = "install" ] && [ -d "$dir_name" ]; then
    echo "  跳过已存在的目录 $dir_name"
    continue
  fi
  
  # 解压文件
  if [ -f "$archive" ]; then
    echo "  解压 $archive..."
    tar -xzf "$archive"
  else
    echo "  跳过 $archive (文件不存在)"
    continue
  fi
  
  # 进入解压后的目录
  if [ ! -d "$dir_name" ]; then
    echo "  错误：目录 $dir_name 不存在"
    continue
  fi
  
  cd "$dir_name"
  
  # 定义清理函数，在出错时调用
  cleanup_on_error() {
    echo "  编译出错，正在清理目录 $dir_name..."
    cd "$THIRD_PARTY_DIR"
    rm -rf "$dir_name"
    echo "  已删除目录 $dir_name"
    exit 1
  }
  
  # 根据库类型执行不同的编译流程
  if [ "$dir_name" = "x264" ]; then
    # x264项目的特殊处理
    echo "  配置x264项目..."
    
    # 根据是否交叉编译设置配置选项
    if [ -n "$CROSS_PREFIX" ]; then
      # 交叉编译配置
      if [ -n "$HOST" ]; then
        ./configure --prefix="$INSTALL_DIR" --disable-asm --enable-shared --enable-static --enable-pic --host="$HOST" || cleanup_on_error
      else
        ./configure --prefix="$INSTALL_DIR" --disable-asm --enable-shared --enable-static --enable-pic --host=${CROSS_PREFIX%-} || cleanup_on_error
      fi
    else
      # 本地编译配置
      ./configure --prefix="$INSTALL_DIR" --disable-asm --enable-shared --enable-static --enable-pic || cleanup_on_error
    fi
    
    echo "  编译x264项目..."
    make -j$(nproc) || cleanup_on_error
    
    echo "  安装x264项目..."
    make install || cleanup_on_error
    
  elif [ "$dir_name" = "x265_git" ]; then
    # x265_git项目的特殊处理
    echo "  CMake项目(x265)，创建构建目录..."
    mkdir -p build
    cd build
    
    # 根据是否交叉编译设置配置选项
    if [ -n "$CROSS_PREFIX" ]; then
      # 交叉编译配置
      cmake ../source -DCMAKE_INSTALL_PREFIX="$INSTALL_DIR" -DENABLE_SHARED=ON -DENABLE_PIC=ON -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 -DCMAKE_C_COMPILER=$CC -DCMAKE_CXX_COMPILER=$CXX -DENABLE_ASSEMBLY=OFF -DCPU_FLAGS=armv8-a -DCMAKE_EXE_LINKER_FLAGS="-ldl" -DCMAKE_SHARED_LINKER_FLAGS="-ldl" || cleanup_on_error
    else
      # 本地编译配置
      cmake ../source -DCMAKE_INSTALL_PREFIX="$INSTALL_DIR" -DENABLE_SHARED=ON -DENABLE_PIC=ON -DENABLE_ASSEMBLY=OFF -DCMAKE_EXE_LINKER_FLAGS="-ldl" -DCMAKE_SHARED_LINKER_FLAGS="-ldl" || cleanup_on_error
    fi
    
    echo "  编译x265项目..."
    make -j$(nproc) || cleanup_on_error
    
    echo "  安装x265项目..."
    make install || cleanup_on_error
    
    cd ..  # 离开build目录
    
  elif [[ "$dir_name" == openssl* ]]; then
    # OpenSSL项目的特殊处理
    echo "  配置OpenSSL项目..."
    
    # 根据是否交叉编译设置配置选项
    if [ -n "$CROSS_PREFIX" ]; then
      # 交叉编译配置
      # 对于aarch64交叉编译，使用linux-aarch64目标
      if [[ "$CROSS_PREFIX" == *"aarch64"* ]]; then
        ./Configure linux-aarch64 --prefix="$INSTALL_DIR" --openssldir="$INSTALL_DIR/ssl" no-shared no-asm || cleanup_on_error
      else
        # 其他交叉编译情况
        ./Configure linux-generic32 --prefix="$INSTALL_DIR" --openssldir="$INSTALL_DIR/ssl" no-shared no-asm || cleanup_on_error
      fi
    else
      # 本地编译配置
      ./Configure linux-x86_64 --prefix="$INSTALL_DIR" --openssldir="$INSTALL_DIR/ssl" no-shared no-asm || cleanup_on_error
    fi
    
	make clean
    echo "  编译OpenSSL项目..."
    make -j$(nproc) || cleanup_on_error
    
    echo "  安装OpenSSL项目..."
    make install || cleanup_on_error
  
  elif [ -f "Configure" ]; then
    # 标准autotools项目
    echo "  配置项目..."
    
    # 根据是否交叉编译设置配置选项
    if [ -n "$CROSS_PREFIX" ]; then
      # 交叉编译配置
      if [ -n "$HOST" ]; then
        ./Configure --prefix="$INSTALL_DIR" --host="$HOST" || cleanup_on_error
      else
        ./Configure --prefix="$INSTALL_DIR" || cleanup_on_error
      fi
    else
      # 本地编译配置
      ./configure --prefix="$INSTALL_DIR" || cleanup_on_error
    fi
    
    echo "  编译项目..."
    make -j$(nproc) || cleanup_on_error
    
    echo "  安装项目..."
    make install || cleanup_on_error
    
  elif [ -f "configure" ]; then
    # 标准autotools项目
    echo "  配置项目..."
    
    # 根据是否交叉编译设置配置选项
    if [ -n "$CROSS_PREFIX" ]; then
      # 交叉编译配置
      if [ -n "$HOST" ]; then
        ./configure --prefix="$INSTALL_DIR" --host="$HOST" || cleanup_on_error
      else
        ./configure --prefix="$INSTALL_DIR" || cleanup_on_error
      fi
    else
      # 本地编译配置
      ./configure --prefix="$INSTALL_DIR" || cleanup_on_error
    fi

    make clean
    echo "  编译项目..."
    make -j$(nproc) || cleanup_on_error
    
    echo "  安装项目..."
    make install || cleanup_on_error
    
  elif [ -f "CMakeLists.txt" ]; then
    # CMake项目
    echo "  CMake项目，创建构建目录..."
    mkdir -p build
    cd build
	rm -rf *
    
    # 根据是否交叉编译设置配置选项
    if [ -n "$CROSS_PREFIX" ]; then
      # 交叉编译配置
      cmake .. -DCMAKE_INSTALL_PREFIX="$INSTALL_DIR" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_INSTALL_BINDIR=bin -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 -DCMAKE_C_COMPILER=$CC -DCMAKE_CXX_COMPILER=$CXX || cleanup_on_error
    else
      # 本地编译配置
      cmake .. -DCMAKE_INSTALL_PREFIX="$INSTALL_DIR" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_INSTALL_BINDIR=bin -DCMAKE_EXE_LINKER_FLAGS=-lpthread || cleanup_on_error
    fi
    
    echo "  编译项目..."
    make -j$(nproc) || cleanup_on_error
    
    echo "  安装项目..."
    make install || cleanup_on_error
    
    cd ..  # 离开build目录
  else
    # 其他类型项目或纯头文件库
    echo "  未识别的项目类型，复制头文件和库文件..."
    # 这里可以添加特殊处理逻辑
    # 例如对于纯头文件库，可以直接复制头文件
    if [ -d "include" ]; then
      cp -r include "$INSTALL_DIR/" || cleanup_on_error
    fi
  fi
  
  # 返回到3rd目录
  cd "$THIRD_PARTY_DIR"
  
  echo "  完成处理 $dir_name"
  echo ""
done

echo "所有第三方库处理完成！"