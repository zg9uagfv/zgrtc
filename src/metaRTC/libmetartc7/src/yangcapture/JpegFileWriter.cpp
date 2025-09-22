#include "JpegFileWriter.h"
#include <cstring>

JpegFileWriter::JpegFileWriter()
    : m_file(nullptr), m_frameCount(0), m_maxFrames(100) {}

JpegFileWriter::~JpegFileWriter() {
  closeFile();
}

int JpegFileWriter::openFile(const char* filename) {
  if (m_file != nullptr) {
    fclose(m_file);
    m_file = nullptr;
  }
  
  m_file = fopen(filename, "wb");
  if (m_file == nullptr) {
    return -1;
  }
  
  m_frameCount = 0;
  return 0;
}

void JpegFileWriter::closeFile() {
  if (m_file != nullptr) {
    fclose(m_file);
    m_file = nullptr;
  }
}

int JpegFileWriter::writeFrame(const char* frame, int frame_size) {
  if (m_file == nullptr || frame == nullptr || frame_size <= 0) {
    return -1;
  }
  
  if (m_frameCount >= m_maxFrames) {
    return -1;
  }
  
  size_t written = fwrite(frame, 1, frame_size, m_file);
  if (written != static_cast<size_t>(frame_size)) {
    return -1;
  }
  
  m_frameCount++;
  
  // Close file when we've written the maximum number of frames
  if (m_frameCount >= m_maxFrames) {
    closeFile();
  }
  
  return 0;
}

void JpegFileWriter::setMaxFrames(int max_frames) {
  m_maxFrames = max_frames;
}