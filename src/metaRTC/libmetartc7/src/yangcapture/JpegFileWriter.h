#ifndef JPEG_FILE_WRITER_H
#define JPEG_FILE_WRITER_H

#include <stdio.h>
#include "yangutil/yangavinfotype.h"

class JpegFileWriter {
 public:
  JpegFileWriter();
  ~JpegFileWriter();

  int openFile(const char* filename);
  void closeFile();
  int writeFrame(const char* frame, int frame_size);
  void setMaxFrames(int max_frames);

 private:
  FILE* m_file;
  int m_frameCount;
  int m_maxFrames;
};

#endif  // JPEG_FILE_WRITER_H