//
// Copyright (c) 2019-2025 yanggaofeng
//
#include <yangavutil/video/YangYuvConvert.h>
#include <yangencoder/YangEncoderFactory.h>
#include <yangencoder/YangVideoEncoderHandle.h>
#include <yangutil/sys/YangLog.h>
#include <yangutil/yangavinfotype.h>

#define Yang_Enable_YUV_File_Writing 0

#if Yang_Enable_YUV_File_Writing
#include "../yangcapture/YuvFileWriter.h"
YuvFileWriter  m_yuvWriter;
#endif

YangVideoEncoderHandle::YangVideoEncoderHandle(YangContext *pcontext,
                                               YangVideoInfo *pvideoInfo) {
  m_context = pcontext;
  m_isInit = 0;
  m_isStart = 0;
  m_isConvert = 1;
  m_in_videoBuffer = NULL;
  m_out_videoBuffer = NULL;
  m_videoInfo = pvideoInfo;
  m_encInfo = &pcontext->avinfo.enc;
  m_vmd = NULL;
  m_sendMsgToEncoder = 0;
  m_uid = 0;
}

YangVideoEncoderHandle::~YangVideoEncoderHandle(void) {
  if (m_isConvert) {
    stop();
    while (m_isStart) {
      yang_usleep(1000);
    }
  }
  m_videoInfo = NULL;
  m_encInfo = NULL;
  m_in_videoBuffer = NULL;
  m_out_videoBuffer = NULL;
  m_vmd = NULL;
}
void YangVideoEncoderHandle::stop() { stopLoop(); }

void YangVideoEncoderHandle::run() {
  m_isStart = 1;
  startLoop();
  m_isStart = 0;
}
void YangVideoEncoderHandle::sendMsgToEncoder(YangRequestType request) {
  m_sendMsgToEncoder = 1;
  m_request.request = request;
  m_request.requestValue = 0;
}
void YangVideoEncoderHandle::setVideoMetaData(YangVideoMeta *pvmd) {
  m_vmd = pvmd;
}

void YangVideoEncoderHandle::init() { m_isInit = 1; }

void YangVideoEncoderHandle::setInVideoBuffer(YangVideoBuffer *plist) {
  m_in_videoBuffer = plist;
}
void YangVideoEncoderHandle::setOutVideoBuffer(YangVideoEncoderBuffer *plist) {
  m_out_videoBuffer = plist;
}
void YangVideoEncoderHandle::onVideoData(YangFrame *pframe) {
  if (pframe->nb > 4) {
    m_out_videoBuffer->putEVideo(pframe);
  }
}
void YangVideoEncoderHandle::onAudioData(YangFrame *pframe) {}
void YangVideoEncoderHandle::startLoop() {
  m_isConvert = 1;
  YangVideoInfo para;
  YangYuvConvert yuv;
  memcpy(&para, m_videoInfo, sizeof(YangVideoInfo));

#if Yang_Enable_YUV_File_Writing
  // 初始化YuvFileWriter
  m_yuvWriter.openFile("./video_encoder_output.yuv");
#endif

  int32_t isTrans = (para.width != para.outWidth ? 1 : 0);
  int32_t isHw = m_videoInfo->videoEncHwType;

  int32_t bitLen = para.bitDepth == 8 ? 1 : 2;
  int32_t m_in_fileSize = bitLen * para.width * para.height * 3 / 2;
  int32_t m_out_fileSize = bitLen * para.outWidth * para.outHeight * 3 / 2;

  uint8_t *outVideoSrc = NULL;
  if (isTrans) {
    outVideoSrc = new uint8_t[para.outWidth * para.outHeight * 3 / 2];
  }

  if (m_in_videoBuffer != NULL) m_in_videoBuffer->resetIndex();
  if (m_out_videoBuffer != NULL) m_out_videoBuffer->resetIndex();

  YangEncoderFactory ydf;
  YangVideoEncoder *t_Encoder = ydf.createVideoEncoder(m_videoInfo);

  t_Encoder->init(m_context, m_videoInfo);
  t_Encoder->setVideoMetaData(m_vmd);

  uint8_t *nv12Src = NULL;

  if (isHw) nv12Src = new uint8_t[m_in_fileSize];
  int64_t t_preTimestamp = 0;
  int32_t wid = m_videoInfo->width;
  int32_t hei = m_videoInfo->height;
  YangFrame videoFrame;
  memset(&videoFrame, 0, sizeof(YangFrame));

  while (m_isConvert == 1) {
    if (m_in_videoBuffer->size() == 0) {
      yang_usleep(20000);
      continue;
    }
    uint8_t *tmp = NULL;
    uint8_t *tmpsrc = NULL;

    tmpsrc = m_in_videoBuffer->getVideoRef(&videoFrame);

    if (!tmpsrc) continue;

#if Yang_Enable_YUV_File_Writing
    // 添加YuvFileWriter调用
    m_yuvWriter.writeFrame(videoFrame.payload, videoFrame.nb, m_videoInfo->width, m_videoInfo->height, YangYuy2);//m_videoInfo->videoEncoderFormat);
#endif
      // t_Encoder->encode will call this->onVideoData (by zg9uagfv)
    if (isHw) {
#if Yang_OS_ANDROID
      if (para.videoCaptureFormat == YangI420) {
        if (para.videoEncoderFormat == YangI420) tmp = tmpsrc;
        if (para.videoEncoderFormat == YangNv12) {
          yuv.i420tonv12(tmpsrc, nv12Src, wid, hei);
          tmp = nv12Src;
        }
        // if(m_encoderVideoFormat==YangArgb)
        // m_yuv.i420torgba(pBuffer,m_buf,m_width,m_height);
      }
#else
      if (para.videoEncoderFormat == YangI420) {
        yuv.i420tonv12(tmpsrc, nv12Src, wid, hei);
        tmp = nv12Src;
      }
      if (para.videoEncoderFormat == YangArgb) {
        tmp = tmpsrc;
      }
#endif

    } else {
      tmp = tmpsrc;
    }

    if (t_preTimestamp) {
      if (videoFrame.pts <= t_preTimestamp) {
        tmp = NULL;
        continue;
      }
    }
    t_preTimestamp = videoFrame.pts;
    if (m_sendMsgToEncoder == 1) {
      t_Encoder->sendMsgToEncoder(&m_request);
      m_sendMsgToEncoder = 0;
    }

    videoFrame.uid = m_uid;

    const char *yuv_fmt_str = "unknown";
    switch (para.videoEncoderFormat) {
      case 23:
        yuv_fmt_str = "I420";
        break;
      case 24:
        yuv_fmt_str = "YV12";
        break;
      case 26:
        yuv_fmt_str = "NV12";
        break;
      case 0:
        yuv_fmt_str = "YUY2";
        break;
      case 2:
        yuv_fmt_str = "RGBA";
        break;
      case 5:
        yuv_fmt_str = "BGR";
        break;
      case 8:
        yuv_fmt_str = "ARGB";
        break;
      default:
        break;
    }
    if (isTrans) {
      yuv.scaleI420(tmp, outVideoSrc, para.width, para.height, para.outWidth,
                    para.outHeight);
      videoFrame.payload = outVideoSrc;
      videoFrame.nb = m_out_fileSize;
#if Yang_Enable_YUV_File_Writing
      // 添加YuvFileWriter调用
      //m_yuvWriter.writeFrame(outVideoSrc, m_out_fileSize, para.outWidth, para.outHeight, YangI420);
#endif
      // t_Encoder->encode will call this->onVideoData (by zg9uagfv)
      t_Encoder->encode(&videoFrame, this);
    } else {
      videoFrame.payload = tmp;
      videoFrame.nb = m_in_fileSize;
#if Yang_Enable_YUV_File_Writing
      // 添加YuvFileWriter调用
      //m_yuvWriter.writeFrame(tmp, m_in_fileSize, para.width, para.height, YangI420);
#endif
      // t_Encoder->encode will call this->onVideoData (by zg9uagfv)
      t_Encoder->encode(&videoFrame, this);
    }
    tmp = NULL;
  }

#if Yang_Enable_YUV_File_Writing
  // 关闭YuvFileWriter
  m_yuvWriter.closeFile();
#endif

  yang_deleteA(outVideoSrc);
  yang_deleteA(nv12Src);
  yang_delete(t_Encoder);
}

void YangVideoEncoderHandle::stopLoop() { m_isConvert = 0; }
