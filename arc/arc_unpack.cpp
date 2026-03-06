#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <memory>
#include <algorithm>
#include <windows.h>

#pragma pack(push, 1)

// 文件头结构体
struct Arc20Header {
    char magic[12];        // 魔术字符串 "BURIKO ARC20" (12 字节)
    uint32_t fileCount;    // 文件数量 (4 字节)
};

// 条目结构体
struct Arc20IndexEntry {
    char filename[0x60];  // 文件名 (96 字节)
    uint32_t offset;      // 文件偏移量 (4 字节)
    uint32_t size;        // 文件大小 (4 字节)
    uint8_t padding[0x18]; // 填充 (24 字节)
};

#pragma pack(pop)

uint32_t ReadU32LittleEndian(std::istream& file) {
    uint32_t value;
    file.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

std::string ReadString(std::istream& file, size_t length) {
    std::vector<char> buffer(length);
    file.read(buffer.data(), length);
    return std::string(buffer.begin(), buffer.end());
}

// Function to parse ARC20 file header
void ReadHeader(std::ifstream& file, Arc20Header& header) {
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (std::string(header.magic, 12) != "BURIKO ARC20") {
        throw std::runtime_error("Invalid ARC20 header.");
    }
}

// Function to parse the index section of the ARC20 file
void ReadIndex(std::ifstream& file, uint32_t fileCount, std::vector<Arc20IndexEntry>& indexEntries) {
    for (uint32_t i = 0; i < fileCount; ++i) {
        Arc20IndexEntry entry;
        file.read(reinterpret_cast<char*>(&entry), sizeof(entry));
        indexEntries.push_back(entry);
    }
}

// Function to save the extracted file to disk
void SaveFile(const std::string& outputPath, const std::string& filename, const std::vector<char>& data) {
    std::string fullPath = outputPath + "\\" + filename;
    HANDLE hFile = CreateFileA(fullPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hFile == INVALID_HANDLE_VALUE) {
		int errorCode = GetLastError();
        throw std::runtime_error("Failed to create output file: " + fullPath + " Err :" + std::to_string(errorCode));
    }

    DWORD written = 0;
    BOOL result = WriteFile(hFile, data.data(), (DWORD)data.size(), &written, NULL);
    CloseHandle(hFile);
    if (!result || written != data.size()) {
        throw std::runtime_error("Failed to write file: " + fullPath);
    }
}

// Function to extract each file from the ARC20 archive
void ExtractFiles(std::ifstream& file, const std::vector<Arc20IndexEntry>& indexEntries, const std::string& outputPath) {
    for (size_t i = 0; i < indexEntries.size(); ++i) {
        const Arc20IndexEntry& entry = indexEntries[i];
        std::string fileName(entry.filename);
        uint32_t offset = entry.offset;
        uint32_t size = entry.size;

        std::cout << "Extracting: " << fileName << " (" << size << " bytes)\n";

        // Seek to the file's starting position
        file.seekg(offset, std::ios::beg);
        std::vector<char> buffer(size);
        file.read(buffer.data(), size);

        // Save the extracted file
        SaveFile(outputPath, fileName, buffer);
    }
}

void Unpack(std::ifstream& inputFile, const std::string& outputPath) {
    Arc20Header header;
    ReadHeader(inputFile, header);
    uint32_t fileCount = header.fileCount;

    // Read and parse index entries
    std::vector<Arc20IndexEntry> indexEntries;
    ReadIndex(inputFile, fileCount, indexEntries);

    // Extract files
    ExtractFiles(inputFile, indexEntries, outputPath);

    std::cout << "Extraction completed!" << std::endl;
}
