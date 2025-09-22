# zgrtc

## 项目简介 (Project Introduction)

zgrtc 是一个用 C++ 实现的实时音视频推流（WebRTC/WHIP）Demo，支持将本地音视频流推送到流媒体服务器。适合做 WebRTC/WHIP 推流端的二次开发或学习参考。

zgrtc is a C++ implemented real-time audio and video streaming (WebRTC/WHIP) demo that supports pushing local audio and video streams to streaming servers. It is suitable for secondary development or learning reference as a WebRTC/WHIP streaming client.

## 核心功能 (Core Features)

1. **MJPEG视频采集 (MJPEG Video Capture)**：支持从摄像头设备采集MJPEG格式视频流
   Support capturing MJPEG format video streams from camera devices

2. **格式转换 (Format Conversion)**：将MJPEG视频帧转换为YUV420格式以进行后续处理
   Convert MJPEG video frames to YUV420 format for subsequent processing

3. **流媒体推送 (Streaming Push)**：通过CAST WHIP协议将编码后的视频流推送到SRS流媒体服务器
   Push encoded video streams to SRS streaming servers via CAST WHIP protocol

---

## 目录结构说明 (Directory Structure)

- `src/main.cpp`：程序入口，支持推流（push）和 P2P（演示用）。
  Program entry point, supports streaming (push) and P2P (for demonstration).

- `src/yangpush/`：推流相关核心代码。
  Core code related to streaming.

- `src/video/`：视频类型定义。
  Video type definitions.

- `installed/lib/`：编译后生成的静态库文件。
  Static library files generated after compilation.

- `installed/include/`：各模块头文件。
  Header files for various modules.

- `installed/bin/`：编译后生成的可执行文件。
  Executable files generated after compilation.

- `3rd/`：第三方依赖源码（如 openh264、x264、libyuv 等）。
  Third-party dependency source code (such as openh264, x264, libyuv, etc.).

- `yang_config.ini`：音视频、RTC、系统等参数配置文件。
  Configuration file for audio/video, RTC, system and other parameters.

- `run.sh`：一键运行脚本示例。
  One-click run script example.

- `scripts/build_all.sh`：一键自动构建脚本，支持多种命令，推荐使用。
  One-click automatic build script, supports multiple commands, recommended for use.

- `src/metaRTC/`：metaRTC 相关依赖库源码，CMake 会自动编译。
  metaRTC related dependency library source code, CMake will automatically compile.

---

## 编译方法 (Build Instructions)

### 快速开始（推荐）(Quick Start - Recommended)

1. **首次克隆项目 (First Time Cloning the Project)**：

   ```bash
   git clone <your-repo-url>
   cd zgrtc

   # 一键构建所有内容（包括依赖库）
   # One-click build all content (including dependencies)
   ./scripts/build_all.sh
   ```

2. **依赖环境 (Dependencies)**：
   - CMake 3.10+
   - g++、make、autoconf、libtool
   - ALSA 音频库（系统自带或手动安装）
     ALSA audio library (system built-in or manually installed)

### 详细构建选项 (Detailed Build Options)

```bash
# 完整构建流程（推荐）
# Complete build process (recommended)
./scripts/build_all.sh

# 只构建第三方依赖库（会自动初始化submodules）
# Build only third-party dependencies (will automatically initialize submodules)
./scripts/build_all.sh --deps-only

# 跳过依赖库构建，直接构建主项目
# Skip dependency library build, directly build the main project
./scripts/build_all.sh --skip-deps

# 清理所有构建文件（包括installed目录中的内容）
# Clean all build files (including content in the installed directory)
./scripts/build_all.sh --clean
```

### 传统构建方法（已弃用）(Traditional Build Method - Deprecated)

```bash
sh build.sh [命令]
sh build.sh [command]
```

> **注意：** 现在推荐使用 `./scripts/build_all.sh` 进行构建，它会自动管理所有依赖库。
> **Note:** It is now recommended to use `./scripts/build_all.sh` for building, as it automatically manages all dependencies.

### 依赖库管理 (Dependency Management)

项目使用 Git Submodule 管理第三方依赖库，包括：
The project uses Git Submodule to manage third-party dependencies, including:

- x264、OpenH264（视频编码）
  x264, OpenH264 (video encoding)
- libyuv（图像处理）
  libyuv (image processing)
- SpeexDSP、Opus（音频处理）
  SpeexDSP, Opus (audio processing)
- usrsctp、libsrtp（网络协议）
  usrsctp, libsrtp (network protocols)
- OpenSSL（加密）
  OpenSSL (encryption)

详细说明请参考：[Submodule 使用指南](docs/SUBMODULE_GUIDE.md)
For detailed instructions, please refer to: [Submodule Usage Guide](docs/SUBMODULE_GUIDE.md)

---

## CMake 推荐用法 (Recommended CMake Usage)

- 主工程自动通过 `add_subdirectory(src/metaRTC)` 管理 metaRTC 相关库。
  The main project automatically manages metaRTC-related libraries through `add_subdirectory(src/metaRTC)`.

- 推荐在 `target_link_libraries` 里直接写库目标名（如 `yangwhip7`、`metartc7`、`metartccore7`），CMake 会自动处理依赖和编译顺序。
  It is recommended to directly write library target names (such as `yangwhip7`, `metartc7`, `metartccore7`) in `target_link_libraries`, and CMake will automatically handle dependencies and compilation order.

---

## 配置说明 (Configuration Instructions)

- 修改 `yang_config.ini` 可调整音视频采集、编码、RTC、系统参数。
  Modify `yang_config.ini` to adjust audio/video capture, encoding, RTC, and system parameters.

- 常用配置如采样率、分辨率、码率、推流服务器地址等都可在此文件中设置。
  Common configurations such as sample rate, resolution, bitrate, and streaming server address can all be set in this file.

---

## 运行方法 (Running Instructions)

- 推流模式（WHIP）：
  Streaming mode (WHIP):
  ```bash
  ./installed/bin/hs_webrtc_exe push "http://your_server/whip?app=live&stream=test"
  ```
  或直接运行脚本：
  Or run the script directly:
  ```bash
  sh run.sh
  ```
- 退出推流：输入 `quit` 回车即可。
  To stop streaming: type `quit` and press Enter.

---

## 典型应用场景 (Typical Application Scenarios)

- 本地摄像头/麦克风采集，编码后推送到支持 WHIP 协议的流媒体服务器。
  Local camera/microphone capture, encoded and pushed to streaming servers that support the WHIP protocol.

- 可作为 WebRTC/WHIP 推流端的开发基础。
  Can be used as a development foundation for WebRTC/WHIP streaming clients.

---

## 贡献/支持 (Contribution/Support)

- 欢迎提 issue 或 PR 交流改进。
  Welcome to submit issues or PRs for communication and improvement.

- 有问题可通过 issue 或邮件联系维护者。
  If you have any questions, you can contact the maintainer through issues or email.
