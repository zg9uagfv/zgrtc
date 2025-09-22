//
// Copyright (c) 2019-2025 yanggaofeng
//
#include <yangencoder/YangH264EncoderSoft.h>
#include <yangutil/sys/YangEndian.h>
#include <yangutil/sys/YangLog.h>
#include <yangutil/yangavinfotype.h>

// 添加宏定义，用于控制H.264文件写入
#define ENABLE_H264_FILE_WRITING 0  // 平时设置为0，需要时设置为1

#if ENABLE_H264_FILE_WRITING
#include <stdio.h>
static FILE* h264_file = NULL;
static int frame_count = 0;
static void init_h264_file() {
    if (h264_file == NULL) {
        h264_file = fopen("./output.h264", "wb");
    }
}
static void write_h264_frame(uint8_t* data, int len) {
    if (h264_file && frame_count < 100) {  // 限制写入100帧
        fwrite(data, 1, len, h264_file);
        frame_count++;
        fflush(h264_file);
    }
}
static void close_h264_file() {
    if (h264_file) {
        fclose(h264_file);
        h264_file = NULL;
    }
}
#endif

#define HEX2BIN(a) (((a) & 0x40) ? ((a) & 0xf) + 9 : ((a) & 0xf))

int32_t YangH264EncoderSoft::hex2bin(char *str, char **hex) {
  char *ptr;
  int32_t i, l = strlen(str);
  if (l & 1) return 0;
  *hex = (char *)malloc(l / 2);
  ptr = *hex;
  if (!ptr) return 0;
  for (i = 0; i < l; i += 2)
    *ptr++ = (HEX2BIN(str[i]) << 4) | HEX2BIN(str[i + 1]);
  return l / 2;
}
#if Yang_X264_So
void YangH264EncoderSoft::loadLib() {
  yang_x264_param_default =
      (void (*)(x264_param_t *))m_lib.loadFunction("x264_param_default");
  yang_x264_param_default_preset = (int32_t(*) (
      x264_param_t *, const char *preset,
      const char *tune))m_lib.loadFunction("x264_param_default_preset");
  yang_x264_param_apply_profile =
      (int32_t(*)(x264_param_t *, const char *profile))m_lib.loadFunction(
          "x264_param_apply_profile");
  char s[30];
  memset(s, 0, 30);
  sprintf(s, "x264_encoder_open_%d", X264_BUILD);
  yang_x264_encoder_open = (x264_t * (*)(x264_param_t *)) m_lib.loadFunction(s);
  yang_x264_picture_alloc =
      (int32_t(*)(x264_picture_t * pic, int32_t i_csp, int32_t i_width,
                  int32_t i_height)) m_lib.loadFunction("x264_picture_alloc");
  yang_x264_encoder_encode =
      (int32_t(*)(x264_t *, x264_nal_t * *pp_nal, int32_t * pi_nal,
                  x264_picture_t * pic_in, x264_picture_t * pic_out))
          m_lib.loadFunction("x264_encoder_encode");
  yang_x264_picture_clean =
      (void (*)(x264_picture_t *pic))m_lib.loadFunction("x264_picture_clean");
  yang_x264_encoder_close =
      (void (*)(x264_t *))m_lib.loadFunction("x264_encoder_close");
}
void YangH264EncoderSoft::unloadLib() {
  yang_x264_param_default_preset = NULL;
  yang_x264_param_default = NULL;
  yang_x264_param_apply_profile = NULL;
  yang_x264_picture_alloc = NULL;
  yang_x264_encoder_encode = NULL;
  yang_x264_picture_clean = NULL;
  yang_x264_encoder_close = NULL;
  yang_x264_encoder_open = NULL;
}
#endif
YangH264EncoderSoft::YangH264EncoderSoft() {
  m_nal = NULL;
  m_264Nal = NULL;
  m_sendKeyframe = 0;
  m_264Pic = NULL;
  m_264Handle = NULL;
  nal_len = 0;
  destLength = 0;
  m_i264Nal = 0;
  nal_len = 0;
  m_hasHeader = false;
#if Yang_Enable_YUV_File_Writing
  // 初始化YuvFileWriter并打开文件
  m_yuvWriter.openFile("./encoder_soft_output.yuv");
#endif
#if Yang_X264_So
  unloadLib();
#endif
}

YangH264EncoderSoft::~YangH264EncoderSoft(void) {
  yang_x264_picture_clean(m_264Pic);
  yang_x264_encoder_close(m_264Handle);
  m_264Pic = NULL;
  m_264Handle = NULL;
  m_264Nal = NULL;

  m_nal = NULL;
#if Yang_Enable_YUV_File_Writing
  // 关闭YuvFileWriter文件
  m_yuvWriter.closeFile();
  #endif
#if Yang_X264_So
  unloadLib();
  m_lib.unloadObject();
#endif
}
void YangH264EncoderSoft::sendMsgToEncoder(YangRtcEncoderMessage *msg) {
  if (msg->request == Yang_Req_Sendkeyframe) {
    m_sendKeyframe = 1;
  } else if (msg->request == Yang_Req_HighLostPacketRate) {
  } else if (msg->request == Yang_Req_LowLostPacketRate) {
  }
}

void YangH264EncoderSoft::setVideoMetaData(YangVideoMeta *pvmd) {}
void YangH264EncoderSoft::initX264Param(YangVideoInfo *pvp,
                                        YangVideoEncInfo *penc,
                                        x264_param_t *param) {
  param->i_width = pvp->outWidth;    // 设置编码帧宽度
  param->i_height = pvp->outHeight;  // 设置编码帧高度
  param->i_bframe = 0;               // 禁用B帧
  param->b_cabac = 0;                // 禁用CABAC熵编码
  param->i_bitdepth = pvp->bitDepth; // 设置像素位深度

  param->b_interlaced = 0;           // 禁用隔行扫描

  param->i_level_idc = penc->level_idc; // 设置H.264级别IDC

  if (penc->preset > 4) {            // 当预设值大于4时设置码率控制参数
    param->rc.i_qp_min = 10;         // 最小量化参数
    param->rc.i_qp_max = 30;         // 最大量化参数
    param->rc.i_qp_constant = 26;    // 恒定量化参数
  }

  /*
  - 1.i_fps_num 和 i_fps_den ：共同决定编码输出的帧率
  - 2.i_keyint_max ：关键帧的最大间隔，影响视频的随机访问点密度
  - 3.i_keyint_min ：关键帧的最小间隔
  - 4.i_log_level ：控制编码器输出的日志详细程度
  - 5.i_threads ：并行编码使用的线程数量，影响编码性能
  */
  param->i_fps_num = pvp->frame;  // 设置编码帧率的分子部分（帧率 = i_fps_num / i_fps_den）
  param->i_fps_den = 1;           // 设置编码帧率的分母部分（通常为1）
  param->i_keyint_max = pvp->frame * 6;  // 设置关键帧（IDR帧）的最大间隔，这里是帧率的6倍
  param->i_keyint_min = pvp->frame;      // 设置关键帧的最小间隔
  param->i_log_level = X264_LOG_ERROR;   // 设置x264库的日志级别，只显示错误信息
  param->i_threads = penc->enc_threads;  // 设置编码使用的线程数

  param->rc.b_mb_tree = 0;        // 禁用宏块树码率控制
}
int32_t YangH264EncoderSoft::init(YangContext *pcontext,
                                  YangVideoInfo *videoInfo) {
  if (m_isInit == 1) return Yang_Ok;
#if Yang_X264_So
  m_lib.loadObject("libx264");
  loadLib();
#endif
  YangVideoEncInfo *encInfo = &pcontext->avinfo.enc;
  setVideoPara(videoInfo, encInfo);
  x264_param_t *param = new x264_param_t();  // 创建x264参数结构体实例
  // 根据预设值选择不同的参数初始化方式
  if (encInfo->preset < 5)
    // 使用预设名称和zerolatency调优来初始化参数，适用于实时编码
    yang_x264_param_default_preset(param, x264_preset_names[encInfo->preset],
                                   "zerolatency");
  else
    // 使用默认参数初始化
    yang_x264_param_default(param);
  // if (penc->preset < 5)
  //	yang_x264_param_default_preset(param, x264_preset_names[penc->preset],
  // x264_tune_names[7]);
  // 应用baseline配置文件，确保兼容性
  yang_x264_param_apply_profile(param, x264_profile_names[0]);
  // 初始化自定义的x264参数
  initX264Param(videoInfo, encInfo, param);
  
  // 保存图像宽度和高度
  m_width = param->i_width;
  m_height = param->i_height;
  // 设置是否包含SPS/PPS头部信息
  // 当createMeta为false时，m_hasHeader为true，表示需要包含头部
  m_hasHeader = !encInfo->createMeta;
  // 设置是否重复发送SPS/PPS头部
  param->b_repeat_headers = m_hasHeader ? 1 : 0;

  // 创建并初始化x264图像结构体
  m_264Pic = new x264_picture_t();
  memset(m_264Pic, 0, sizeof(x264_picture_t));
  // set default param
  // 禁用切片线程，确保编码顺序
  param->b_sliced_threads = 0;

  // 打开x264编码器
  if ((m_264Handle = yang_x264_encoder_open(param)) == NULL) {
    yang_error("RE init x264_encoder_open failed\n");
    exit(1);
  }
  // 根据位深度确定像素格式
  int32_t x264Format =
      videoInfo->bitDepth == 8 ? X264_CSP_I420 : X264_CSP_HIGH_DEPTH;

  // 为图像分配内存
  yang_x264_picture_alloc(m_264Pic, x264Format, param->i_width,
                          param->i_height);
  // 设置图像类型为自动，让编码器自动选择帧类型
  m_264Pic->i_type = X264_TYPE_AUTO;

  m_isInit = 1;
  delete param;
  param = NULL;
  return Yang_Ok;
}

int32_t YangH264EncoderSoft::encode(YangFrame *pframe,
                                    YangEncoderCallback *pcallback) {
  int nalutype = 0;
  bool isKeyFrame = false;
  memcpy(m_264Pic->img.plane[0], pframe->payload, pframe->nb);

#if Yang_Enable_YUV_File_Writing
  // 在这里添加YUV文件写入代码
  // 使用YUVFileWriter写入YUV数据
  m_yuvWriter.writeFrame(pframe->payload, pframe->nb, m_width, m_height, YangI420);
  #endif

  destLength = 0;
  int32_t frametype = YANG_Frametype_P;
  if (m_sendKeyframe == 1) {
    m_sendKeyframe = 2;
    m_264Pic->i_type = X264_TYPE_IDR;
  }
  // 调用x264编码器进行视频编码，将输入图像帧编码为H.264格式的NAL单元
  // 参数说明：
  // - m_264Handle: x264编码器句柄
  // - &m_264Nal: 指向NAL单元数组的指针，用于存储编码后的数据
  // - &m_i264Nal: 指向NAL单元数量的指针，编码后会更新为实际生成的NAL单元数
  // - m_264Pic: 包含待编码图像数据的输入帧
  // - &pic_out: 输出参数，包含编码后的图像信息
  // 如果编码失败（返回值小于0），则打印错误信息
  if (yang_x264_encoder_encode(m_264Handle, &m_264Nal, &m_i264Nal, m_264Pic,
                               &pic_out) < 0) {
    fprintf(stderr, "x264_encoder_encode failed/n");
  }

#if ENABLE_H264_FILE_WRITING
  init_h264_file();
#endif

  // 遍历编码器生成的所有NAL单元
  for (int32_t i = 0; i < m_i264Nal; i++) {
    // 获取当前NAL单元的有效载荷指针
    m_nal = m_264Nal[i].p_payload;
    // 提取NAL单元类型（通常在NAL头部的第5个字节）
    nalutype = m_nal[4] & kNalTypeMask;
    
    // 检查是否为IDR帧（即时刷新帧，关键帧的一种）
    if ((m_nal[3] & kNalTypeMask) == YangAvcNaluTypeIDR) {
      // IDR帧的NAL长度字段为3字节
      nal_len = 3;
      isKeyFrame = true;
    } else {
      // 检查其他类型的关键帧NAL单元（如SPS、PPS）
      if ((m_nal[4] & 0x60) == 0 || nalutype == YangAvcNaluTypeSPS ||
          nalutype == YangAvcNaluTypePPS) {
        // 如果不包含头部信息，则跳过该NAL单元
        if (!m_hasHeader) continue;
        isKeyFrame = true;
      }
      // 非IDR帧的NAL长度字段为4字节
      nal_len = 4;
    }

    // 如果需要包含头部信息且是关键帧，则添加NAL长度前缀
    if (m_hasHeader && isKeyFrame) {
      // 写入NAL单元长度（大端格式）
      yang_put_be32((char *)(m_vbuffer + destLength),
                    (uint32_t)(m_264Nal[i].i_payload - 4));
      // 复制NAL单元数据（跳过长度字段）
      memcpy(m_vbuffer + destLength + 4, m_nal + nal_len,
             m_264Nal[i].i_payload - nal_len);
      // 更新目标缓冲区长度
      destLength += (m_264Nal[i].i_payload - nal_len + 4);
    } else {
      // 直接复制NAL单元数据
      memcpy(m_vbuffer + destLength, m_nal + nal_len,
             m_264Nal[i].i_payload - nal_len);
      // 更新目标缓冲区长度
      destLength += (m_264Nal[i].i_payload - nal_len);
    }
    // 检查是否为IDR切片，如果是则设置帧类型为I帧
    if (m_264Nal[i].i_type == NAL_SLICE_IDR) frametype = YANG_Frametype_I;
  }
  pframe->payload = m_vbuffer;
  pframe->frametype = frametype;
  pframe->nb = destLength;

#if ENABLE_H264_FILE_WRITING
  write_h264_frame(pframe->payload, pframe->nb);
#endif

  if (pcallback) {
    pcallback->onVideoData(pframe);
  }

  if (m_sendKeyframe == 2) {
    m_264Pic->i_type = X264_TYPE_AUTO;
    m_sendKeyframe = 0;
    yang_trace("\nsendkey.frametype==%d\n", frametype);
  }

  return Yang_Ok;
}
