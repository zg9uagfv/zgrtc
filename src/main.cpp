// C++ standard headers
#include <stdio.h>

#include <cstring>
#include <iostream>
#include <string>

// Third-party and project headers
#include "yangpush/YangPushFactory.h"
#include "yangpush/YangPushHandle.h"
#include "yangrtc/YangPeerConnection.h"
#include "yangrtc/YangPeerInfo.h"
#include "yangutil/sys/YangLog.h"
#include "yangutil/yangavinfo.h"
#include "yangutil/yangavinfotype.h"
#include "yangutil/sys/YangMath.h"

// P2P Sendonly demo function
void DemoP2PSendonly() { return; }

static YangContext* m_context = nullptr;
void RunPush(const char* url, bool is_whip) {
  m_context = new YangContext();
  //m_context->init(const_cast<char*>("yang_config.ini"));
#if Yang_Enable_Openh264
  m_context->avinfo.enc.createMeta = 0;
#else
  m_context->avinfo.enc.createMeta = 1;
#endif
  m_context->avinfo.sys.mediaServer = Yang_Server_Srs;//Yang_Server_Zlm;
  //m_context->avinfo.rtc.rtcLocalPort = 16000;
  m_context->avinfo.rtc.rtcLocalPort = 10000 + yang_random() % 15000;
  m_context->avinfo.enc.createMeta = 1;
  m_context->avinfo.audio.enableAudioFec = yangfalse;
  m_context->avinfo.audio.enableMono = yangfalse;
  m_context->avinfo.audio.sample = 48000;
  m_context->avinfo.audio.channel = 2;
  m_context->avinfo.audio.enableAec = yangfalse;
  m_context->avinfo.audio.audioCacheNum = 8;
  m_context->avinfo.audio.audioCacheSize = 8;
  m_context->avinfo.audio.audioPlayCacheNum = 8;
  m_context->avinfo.audio.audioEncoderType = Yang_AED_OPUS;

  m_context->avinfo.video.videoEncoderFormat = YangI420;
  m_context->avinfo.video.videoCaptureFormat = YangMJPEG;
  m_context->avinfo.video.videoEncoderType = Yang_VED_H264;  // Yang_VED_265;
  m_context->avinfo.video.videoCacheNum = 10;
  m_context->avinfo.video.evideoCacheNum = 10;
  m_context->avinfo.video.videoPlayCacheNum = 10;

  //m_context->avinfo.rtc.rtcLocalPort = 16000;
  m_context->avinfo.enc.enc_threads = 4;

  yang_setLogLevel(m_context->avinfo.sys.logLevel);
  yang_setLogFile(m_context->avinfo.sys.enableLogFile);

  YangVideoInfo screen_info;
  YangVideoInfo out_info;
  std::memset(&screen_info, 0, sizeof(YangVideoInfo));
  std::memset(&out_info, 0, sizeof(YangVideoInfo));
  // yang_init_avinfo(&m_context->avinfo);

  YangPushFactory factory;
  bool has_audio = true;
  bool init_video = false;
  int video_type = Yang_VideoSrc_Camera;
  YangPushHandle* push_handle =
      factory.createPushHandle(has_audio, init_video, video_type, &screen_info,
                               &out_info, m_context, nullptr);
  if (!push_handle) {
    std::cerr << "Failed to create push handle." << std::endl;
    return;
  }
  push_handle->init();
  int ret = push_handle->publish(const_cast<char*>(url), is_whip);
  if (ret != 0) {
    std::cerr << "Push failed, url : " << url << ", code: " << ret << std::endl;
    delete push_handle;
    return;
  }
  std::cout << "Push started. 输入 quit 回车可停止推流..." << std::endl;
  std::string user_input;
  do {
    std::getline(std::cin, user_input);
	    // 添加这行代码，使得输入空行时继续循环而不退出
		if (user_input.empty()) {
			continue;
		  }
  } while (user_input != "quit");
  push_handle->disconnect();
  delete push_handle;
  std::cout << "Push stopped." << std::endl;
}

int main(int argc, char* argv[]) {
  std::string mode = (argc > 1) ? argv[1] : "";
  auto print_usage = [&]() {
    std::cout << "Usage: " << argv[0] << " <mode> [push_url] [whip]"
              << std::endl;
    std::cout << "  mode: push | p2p" << std::endl;
    std::cout << "    push: 需要填写推流地址 [whip] 可选" << std::endl;
    std::cout << "    p2p:  后续参数无效，无需填写 url/whip" << std::endl;
  };
  if (argc < 2 || mode == "help" || mode == "--help" || mode == "-h") {
    print_usage();
    return 0;
  }
  if (mode == "push") {
#if 0
    if (argc < 3) {
      print_usage();
      return 1;
    }
    bool is_whip = false;
    const char* url = argv[2];
    if (argc > 3 && std::strcmp(argv[3], "whip") == 0) {
      is_whip = true;
    }
#else
    const char* url = argv[2];
    bool is_whip = false;
    is_whip = true;
#endif
    printf("Push URL: %s\n", url);
    // 检查 URL 是否包含 &，且没有被引号包裹
    if (strchr(url, '&')) {
      // 检查是否被引号包裹（简单判断首尾字符）
      if (!(url[0] == '"' && url[strlen(url) - 1] == '"')) {
        printf(
            "注意：URL 里有 & 时，建议用引号包裹整个 URL，防止 shell "
            "误解析。\n");
      }
    }
    RunPush(url, is_whip);
  } else if (mode == "p2p") {
    DemoP2PSendonly();
  } else {
    std::cout << "Unknown mode: " << mode << std::endl;
    print_usage();
    return 1;
  }
  return 0;
}
