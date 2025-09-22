#ifndef YUV_FILE_WRITER_H
#define YUV_FILE_WRITER_H

#include <stdio.h>
#include <yangutil/yangavinfotype.h>

class YuvFileWriter {
public:
    YuvFileWriter();
    ~YuvFileWriter();
    
    bool openFile(const char* filename);
    void closeFile();
    bool writeFrame(uint8_t* data, int len, int width, int height, YangColorSpace format);
    void setMaxFrames(int maxFrames) { m_maxFrames = maxFrames; }
    
private:
    FILE* m_file;
    int m_frameCount;
    int m_maxFrames;
    
    int calculateBufferSize(int width, int height, YangColorSpace format);
};

#endif // YUV_FILE_WRITER_H