#pragma once
#include <string>
#include <fstream>

#pragma pack(push, 1)

struct Arc20Header {
    char magic[12];        // 魔术字符串 "BURIKO ARC20" (12 字节)
    uint32_t fileCount;    // 文件数量 (4 字节)
};

struct Arc20IndexEntry {
    char filename[0x60];   // 文件名 (96 字节)
    uint32_t offset;       // 文件偏移量 (4 字节)
    uint32_t size;         // 文件大小 (4 字节)
    uint8_t padding[0x18]; // 填充 (24 字节)
};

#pragma pack(pop)

static_assert(sizeof(Arc20Header) == 16, "Arc20Header size must be 16 bytes");
static_assert(sizeof(Arc20IndexEntry) == 128, "Arc20IndexEntry size must be 128 bytes");

void Unpack(std::ifstream& inputFile, const std::string& outputPath);

void Pack(const std::string& inputPath, std::ofstream& outputStream);
