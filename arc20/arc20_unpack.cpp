#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <memory>
#include <algorithm>
#include <filesystem>
#include <windows.h>
#include "arc20.h"

static uint32_t ReadU32LittleEndian(std::istream& file) {
    uint32_t value;
    file.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

static std::string ReadString(std::istream& file, size_t length) {
    std::vector<char> buffer(length);
    file.read(buffer.data(), length);
    return std::string(buffer.begin(), buffer.end());
}

static void ReadHeader(std::ifstream& file, Arc20Header& header) {
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (std::string(header.magic, 12) != "BURIKO ARC20") {
        throw std::runtime_error("Invalid ARC20 header.");
    }
}

static void ReadIndex(std::ifstream& file, uint32_t fileCount, std::vector<Arc20IndexEntry>& indexEntries) {
    for (uint32_t i = 0; i < fileCount; ++i) {
        Arc20IndexEntry entry;
        file.read(reinterpret_cast<char*>(&entry), sizeof(entry));
        indexEntries.push_back(entry);
    }
}

static void SaveFile(const std::string& outputPath, const std::string& filename, const std::vector<char>& data) {
    std::string fullPath = outputPath + "\\" + filename;
    std::filesystem::path dirPath = std::filesystem::path(fullPath).parent_path();
    if (!std::filesystem::exists(dirPath)) {
        if (!std::filesystem::create_directories(dirPath)) {
            throw std::runtime_error("Failed to create directory: " + dirPath.string());
        }
    }

    HANDLE hFile = CreateFileA(fullPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
		int errorCode = GetLastError();
        throw std::runtime_error("Failed to create output file: " + fullPath + " error code :" + std::to_string(errorCode));
    }

    DWORD written = 0;
    BOOL result = WriteFile(hFile, data.data(), (DWORD)data.size(), &written, NULL);
    CloseHandle(hFile);
    if (!result || written != data.size()) {
        int errorCode = GetLastError();
        throw std::runtime_error("Failed to write file: " + fullPath + " error code :" + std::to_string(errorCode));
    }
}

static void ExtractFiles(std::ifstream& file, const std::vector<Arc20IndexEntry>& indexEntries, const std::string& outputPath) {
    for (size_t i = 0; i < indexEntries.size(); ++i) {
        const Arc20IndexEntry& entry = indexEntries[i];
        std::string fileName(entry.filename);
        uint32_t offset = entry.offset;
        uint32_t size = entry.size;

        std::cout << "Extracting: " << fileName << " (" << size << " bytes)\n";

        file.seekg(offset, std::ios::beg);
        std::vector<char> buffer(size);
        file.read(buffer.data(), size);

        SaveFile(outputPath, fileName, buffer);
    }
}

void Unpack(std::ifstream& inputFile, const std::string& outputPath) {
    Arc20Header header;
    ReadHeader(inputFile, header);
    uint32_t fileCount = header.fileCount;

    std::vector<Arc20IndexEntry> indexEntries;
    ReadIndex(inputFile, fileCount, indexEntries);

    ExtractFiles(inputFile, indexEntries, outputPath);

    std::cout << "Extraction completed!" << std::endl;
}
