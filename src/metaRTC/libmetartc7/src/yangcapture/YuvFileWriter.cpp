#include "YuvFileWriter.h"
#include <stdio.h>
#include <string.h>

YuvFileWriter::YuvFileWriter() : m_file(nullptr), m_frameCount(0), m_maxFrames(100) {}

YuvFileWriter::~YuvFileWriter() {
    closeFile();
}

bool YuvFileWriter::openFile(const char* filename) {
    if (m_file) {
        fclose(m_file);
    }
    
    m_file = fopen(filename, "wb");
    if (!m_file) {
        printf("Failed to open file %s for writing\n", filename);
        return false;
    }
    
    m_frameCount = 0;
    return true;
}

void YuvFileWriter::closeFile() {
    if (m_file) {
        fclose(m_file);
        m_file = nullptr;
    }
}

int YuvFileWriter::calculateBufferSize(int width, int height, YangColorSpace format) {
    switch (format) {
        case YangYuy2:
            return width * height * 2; // YUY2格式每个像素占2字节
        case YangI420:
        case YangYv12:
        case YangNv12:
        case YangNv21:
            return width * height * 3 / 2; // 4:2:0格式每个像素平均占1.5字节
        case YangRgb:
            return width * height * 3; // RGB格式每个像素占3字节
        case YangArgb:
        case YangBgra:
            return width * height * 4; // ARGB/BGRA格式每个像素占4字节
        default:
            return 0; // 未知格式
    }
}

bool YuvFileWriter::writeFrame(uint8_t* data, int len, int width, int height, YangColorSpace format) {
    if (!m_file) {
        printf("File not open\n");
        return false;
    }
    
    if (m_frameCount >= m_maxFrames) {
        printf("Reached maximum frame count (%d)\n", m_maxFrames);
        return false;
    }
    
    // 根据格式计算预期长度
    int expected_len = calculateBufferSize(width, height, format);
    
    // 如果传入的长度与预期长度不符，输出警告
    if (expected_len > 0 && len != expected_len) {
        printf("Warning: data length (%d) does not match expected length (%d) for format %d\n", len, expected_len, format);
    }
    
    // 写入数据
    size_t written = fwrite(data, 1, len, m_file);
    if (written != (size_t)len) {
        printf("Failed to write data to file\n");
        return false;
    }
    
    fflush(m_file); // 确保数据写入磁盘
    m_frameCount++;
    printf("Saved frame %d to file\n", m_frameCount);
    
    // 如果达到最大帧数，关闭文件
    if (m_frameCount >= m_maxFrames) {
        closeFile();
    }
    
    return true;
}