//
// Copyright (c) 2019-2025 yanggaofeng
//

#include <yangcapture/YangVideoCaptureHandle.h>
#include <yangutil/sys/YangLog.h>
#include <yangutil/sys/YangTime.h>
//#include <stdint.h>
//#include <stdlib.h>
#include <turbojpeg.h>
#include <libyuv.h>

// 添加宏定义，用于控制YUV文件写入
#define ENABLE_YUV_FILE_WRITING 0   // 平时设置为0，需要时设置为1
#define ENABLE_MJPEG_FILE_WRITING 0 // 平时设置为0，需要时设置为1
#if ENABLE_YUV_FILE_WRITING
#include "YuvFileWriter.h"
#endif
#if ENABLE_MJPEG_FILE_WRITING
#include "JpegFileWriter.h"
#endif

#if ENABLE_YUV_FILE_WRITING
static YuvFileWriter m_yuvWriter;
#endif
#if ENABLE_MJPEG_FILE_WRITING
static JpegFileWriter m_jpegWriter; // 将 JPEG 写入器移到 cpp 文件中
#endif

/// \brief 将MJPEG格式的图像数据转换为I420格式
/// \param jpeg 指向MJPEG图像数据的指针
/// \param jpeg_sz MJPEG图像数据的大小
/// \param w 指向存储图像宽度的变量的指针
/// \param h 指向存储图像高度的变量的指针
/// \param i420 指向存储转换后I420数据的缓冲区的指针
/// \return 成功时返回0，失败时返回负数错误码
///         - -1: 输入参数无效
///         - -2: 初始化TurboJPEG解压器失败
///         - -3: 解压JPEG头部信息失败
///         - -5: 使用TurboJPEG直接解压YUV失败
///         - -6: 分配RGB缓冲区失败
///         - -7: 使用TurboJPEG解压RGB24失败
///         - -8: 使用libyuv转换RGB24到I420失败
static int mjpeg_to_i420(const uint8_t *jpeg, size_t jpeg_sz, int *w, int *h,
                         uint8_t *i420) {
  tjhandle tj = NULL;
  int ret = 0;
  int jpegSubsamp = 0;
  size_t frame_sz = 0;
  int yuvSize = 0;              // Move declaration before any goto statements
  unsigned char *yuvBuf = NULL; // Move declaration before any goto statements
                                // and initialize to NULL
  unsigned char *rgbBuf = NULL; // Buffer for RGB24 data
  int pitch = 0;

  if (!jpeg || !jpeg_sz || !w || !h || !i420) {
    printf("[ERROR] Invalid input parameters to mjpeg_to_i420\n");
    return -1;
  }

  tj = tjInitDecompress();
  if (!tj) {
    printf("[ERROR] Failed to initialize TurboJPEG decompressor\n");
    return -2;
  }

  /* 1. 解析 JPEG 头，得到宽高和子采样格式 */
  if (tjDecompressHeader2(tj, (unsigned char *)jpeg, jpeg_sz, w, h,
                          &jpegSubsamp) != 0) { /* Add jpegSubsamp parameter */
    printf("[ERROR] Failed to decompress JPEG header\n");
    ret = -3;
    goto out;
  }
  /* 2. 根据子采样格式选择不同的转换路径 */
  if (jpegSubsamp == TJSAMP_420) {
    // JPEG是YUV I420格式，直接使用libturbojpeg转换为I420
    //printf("[DEBUG] JPEG is YUV I420 format, converting directly\n");
    if (tjDecompressToYUV(tj, (unsigned char *)jpeg, jpeg_sz, i420, 0) != 0) {
      printf("[ERROR] Failed to decompress JPEG to YUV\n");
      ret = -5;
      goto out;
    } else {
      printf("[DEBUG] Successfully decompressed JPEG to I420 buffer\n");
    }
  } else if (jpegSubsamp == TJSAMP_422) {
    // JPEG是YUV422格式，先转为RGB24，再使用libyuv转为I420
    // 计算RGB24缓冲区大小
    pitch = (*w) * 3;  // RGB24每像素3字节
    int rgbSize = pitch * (*h);
    rgbBuf = (unsigned char *)malloc(rgbSize);
    if (!rgbBuf) {
      printf("[ERROR] Failed to allocate RGB buffer\n");
      ret = -6;
      goto out;
    }
    // 使用libturbojpeg将JPEG转换为RGB24
	/*
	为什么使用TJPF_BGR?
	libyuv的 RGB24ToI420 函数时，该函数期望的是按BGR顺序存储的像素数据
	（注释中明确说明"RGB little endian (bgr in memory) to I420"）。
	*/
    if (tjDecompress2(tj, (unsigned char *)jpeg, jpeg_sz, rgbBuf, *w, pitch, *h,
                      TJPF_BGR, 0) != 0) {
      printf("[ERROR] Failed to decompress JPEG to RGB24\n");
      ret = -7;
      goto out;
    }
    
    // 使用libyuv将RGB24转换为I420
    if (RGB24ToI420(rgbBuf, pitch,
                    i420, *w,
                    i420 + (*w) * (*h), (*w) / 2,
                    i420 + (*w) * (*h) + ((*w) / 2) * ((*h) / 2), (*w) / 2,
                    *w, *h) != 0) {
      printf("[ERROR] Failed to convert RGB24 to I420\n");
      ret = -8;
      goto out;
    }
  } else {
    // 其他格式，使用原来的直接转换方法（可能不正确，但保持兼容性）
    if (tjDecompressToYUV(tj, (unsigned char *)jpeg, jpeg_sz, i420, 0) != 0) {
      printf("[ERROR] Failed to decompress JPEG to YUV\n");
      ret = -5;
      goto out;
    } else {
      printf("[DEBUG] Successfully decompressed JPEG to I420 buffer\n");
    }
  }
#if ENABLE_MJPEG_FILE_WRITING
  {
    static int jpeg_file_initialized = 0;
    if (!jpeg_file_initialized) {
      m_jpegWriter.openFile("./output.jpg");
      m_jpegWriter.setMaxFrames(100); // 设置最大帧数
      jpeg_file_initialized = 1;
    }
    m_jpegWriter.writeFrame((const char *)jpeg, jpeg_sz);
  }
#endif

out:
  if (tj)
    tjDestroy(tj);
  if (yuvBuf)  // Check if yuvBuf is not NULL before freeing
    free(yuvBuf);
  if (rgbBuf)  // Check if rgbBuf is not NULL before freeing
    free(rgbBuf);
  return ret;
}

YangVideoCaptureHandle::YangVideoCaptureHandle(YangVideoInfo *pcontext) {

  memset(&m_videoFrame, 0, sizeof(YangFrame));
  curstamp = 0;
  basesatmp = 0;
  m_isCapture = 0;
  m_isLivingCaptrue = 0;
  m_isFilm = 0;
  vtick = 0;

  m_start_time = 0;
  m_out_videoBuffer = NULL;
  m_pre_videoBuffer = NULL;
  m_living_out_videoBuffer = NULL;
  m_film_out_videoBuffer = NULL;
  m_width = pcontext->width;
  m_height = pcontext->height;
  m_ylen = m_width * m_height;
  m_ulen = m_ylen >> 2;
  m_buf = NULL;
  m_androidBuf = NULL;
  m_bufLen = m_width * m_height * 3 / 2;

  m_encoderVideoFormat = pcontext->videoEncoderFormat;
  m_captureVideoFormat = pcontext->videoCaptureFormat;
  m_isHardwareEncoder = pcontext->videoEncHwType == Yang_Hw_Soft ? false : true;

  m_rotate = pcontext->rotate;

  // 初始化YUV文件写入器
#if ENABLE_YUV_FILE_WRITING
  m_yuvWriter.openFile("./output.yuv");
  m_yuvWriter.setMaxFrames(100); // 设置最大帧数
#endif
}
YangVideoCaptureHandle::~YangVideoCaptureHandle(void) {
  m_out_videoBuffer = NULL;
  m_pre_videoBuffer = NULL;
  m_living_out_videoBuffer = NULL;
  m_film_out_videoBuffer = NULL;
  yang_deleteA(m_buf);
  yang_deleteA(m_androidBuf);
}
void YangVideoCaptureHandle::setCaptureFormat(int32_t pformat) {
  if ((pformat == YangYuy2 || pformat == YangNv12 || pformat == YangMJPEG) &&
      !m_buf)
    m_buf = new uint8_t[m_bufLen];
}
void YangVideoCaptureHandle::setVideoBuffer(YangVideoBuffer *pbuf) {
  m_out_videoBuffer = pbuf;
}
void YangVideoCaptureHandle::setPreVideoBuffer(YangVideoBuffer *pbuf) {
  m_pre_videoBuffer = pbuf;
}
void YangVideoCaptureHandle::setLivingVideoBuffer(YangVideoBuffer *pbuf) {
  m_living_out_videoBuffer = pbuf;
}
void YangVideoCaptureHandle::setFilmVideoBuffer(YangVideoBuffer *pbuf) {
  m_film_out_videoBuffer = pbuf;
}
void YangVideoCaptureHandle::initstamp() {
  basesatmp = curstamp; //-m_adjust_time*10000;
}

void YangVideoCaptureHandle::putBufferNv21(int64_t startTime, uint8_t *data_y,
                                           uint8_t *data_u) {
  if (m_androidBuf == NULL) {
    m_androidBuf = new uint8_t[m_bufLen];
  }
  m_yuv.nv21toI420(data_y, m_androidBuf, m_width, m_height);
  putBufferAndroid(startTime, m_androidBuf, m_bufLen);
}

void YangVideoCaptureHandle::putBufferAndroid2(int64_t startTime,
                                               uint8_t *data_y, uint8_t *data_u,
                                               uint8_t *data_v) {
  if (m_androidBuf == NULL) {
    m_androidBuf = new uint8_t[m_bufLen];
  }

  if (data_y)
    memcpy(m_androidBuf, data_y, m_ylen);
  if (data_u)
    memcpy(m_androidBuf + m_ylen, data_u, m_ulen);
  if (data_v)
    memcpy(m_androidBuf + m_ylen + m_ulen, data_v, m_ulen);

  putBufferAndroid(startTime, m_androidBuf, m_bufLen);
}
void YangVideoCaptureHandle::putBufferAndroid(int64_t startTime,
                                              uint8_t *pBuffer,
                                              int32_t BufferLen) {
  curstamp = yang_get_system_time();
  if (basesatmp == 0) {
    basesatmp = curstamp;
    if (m_rotate && m_buf == NULL)
      m_buf = new uint8_t[m_bufLen];
  }
  vtick = curstamp - basesatmp;
  if (m_rotate) {
    // if(m_isRotate)
    m_yuv.rotateI420(pBuffer, m_buf, m_width, m_height, (RotationMode)m_rotate);
    // else
    // m_yuv.i420tonv12(pBuffer, m_buf, m_width, m_height);
    m_videoFrame.payload = m_buf;
  } else {
    m_videoFrame.payload = pBuffer;
  }

  m_videoFrame.nb = m_bufLen;
  m_videoFrame.pts = vtick;
  if (m_isCapture && m_out_videoBuffer)
    m_out_videoBuffer->putVideo(&m_videoFrame);
}
void YangVideoCaptureHandle::putBuffer(int64_t pstamtime, uint8_t *pBuffer,
                                       int32_t BufferLen) {
  curstamp = pstamtime;
  if (basesatmp == 0)
    basesatmp = pstamtime;
  vtick = pstamtime - basesatmp;

  m_videoFrame.pts = vtick;
  uint8_t *tmp = NULL;
  if (m_buf) {
    if (m_captureVideoFormat == YangMJPEG) {
      //默认转为YangI420
      int result =
          mjpeg_to_i420(pBuffer, BufferLen, &m_width, &m_height, m_buf);
      // 检查解码结果
      if (result != 0) {
        printf("[ERROR] mjpeg_to_i420 failed with result: %d\n", result);
        // 可以选择跳过此帧或采取其他措施
        return;
      }
      tmp = m_buf;
#if ENABLE_YUV_FILE_WRITING
      m_yuvWriter.writeFrame(m_buf, m_bufLen, m_width, m_height, YangI420);
#endif
    } else if (m_captureVideoFormat == YangYuy2) {
      if (m_encoderVideoFormat == YangI420)
        m_yuv.yuy2toI420(pBuffer, m_buf, m_width, m_height);
      if (m_encoderVideoFormat == YangNv12)
        m_yuv.yuy2tonv12(pBuffer, m_buf, m_width, m_height);
      if (m_encoderVideoFormat == YangArgb)
        m_yuv.yuy2toargb(pBuffer, m_buf, m_width, m_height);
      tmp = m_buf;
      // 保存YUY2格式数据
#if ENABLE_YUV_FILE_WRITING
      m_yuvWriter.writeFrame(pBuffer, BufferLen, m_width, m_height, YangYuy2);
#endif
    } else if (m_captureVideoFormat == YangNv12) {
      if (m_encoderVideoFormat == YangI420) {
        m_yuv.nv12toI420(pBuffer, m_buf, m_width, m_height);
        tmp = m_buf;
        // 保存I420格式数据
#if ENABLE_YUV_FILE_WRITING
        m_yuvWriter.writeFrame(m_buf, m_bufLen, m_width, m_height, YangI420);
#endif
      } else if (m_encoderVideoFormat == YangNv12) {
        tmp = pBuffer;
        // 保存NV12格式数据
#if ENABLE_YUV_FILE_WRITING
        m_yuvWriter.writeFrame(pBuffer, BufferLen, m_width, m_height, YangNv12);
#endif
      }
    } else if (m_captureVideoFormat == YangI420) {
      if (m_encoderVideoFormat == YangI420) {
        tmp = pBuffer;
        // 保存I420格式数据
#if ENABLE_YUV_FILE_WRITING
        m_yuvWriter.writeFrame(pBuffer, BufferLen, m_width, m_height, YangI420);
#endif
      } else if (m_encoderVideoFormat == YangNv12)
        m_yuv.i420tonv12(pBuffer, m_buf, m_width, m_height);
      tmp = m_buf;
      // 保存NV12格式数据
#if ENABLE_YUV_FILE_WRITING
      m_yuvWriter.writeFrame(m_buf, m_bufLen, m_width, m_height, YangNv12);
#endif
    } else if (m_captureVideoFormat == YangArgb) {
      tmp = pBuffer;
      // 保存ARGB格式数据 (注意：ARGB不是YUV格式，这里仅作示例)
#if ENABLE_YUV_FILE_WRITING
      m_yuvWriter.writeFrame(pBuffer, BufferLen, m_width, m_height, YangArgb);
#endif
    }
    m_videoFrame.payload = tmp;
    m_videoFrame.nb = m_bufLen;
    putBuffers();

  } else {
    m_videoFrame.payload = pBuffer;
    m_videoFrame.nb = BufferLen;
    // 保存原始格式数据
#if ENABLE_YUV_FILE_WRITING
    m_yuvWriter.writeFrame(pBuffer, BufferLen, m_width, m_height,
                           (YangColorSpace)m_captureVideoFormat);
#endif
    putBuffers();
  }
  // return;
}

void YangVideoCaptureHandle::putBuffers() {
  if (m_pre_videoBuffer)
    m_pre_videoBuffer->putVideo(&m_videoFrame);
  if (m_isFilm && m_film_out_videoBuffer)
    m_film_out_videoBuffer->putVideo(&m_videoFrame);
  if (m_isCapture && m_out_videoBuffer) {
    m_out_videoBuffer->putVideo(&m_videoFrame);
  }
  if (m_isLivingCaptrue && m_living_out_videoBuffer) {
    m_living_out_videoBuffer->putVideo(&m_videoFrame);
  }
}
