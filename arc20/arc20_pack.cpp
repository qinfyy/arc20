#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <memory>
#include <algorithm>
#include <windows.h>
#include <filesystem>
#include "arc20.h"

static void CopyToFixedBuffer(char* dest, const std::string& src, size_t maxLen) {
    std::fill(dest, dest + maxLen, 0);
	size_t srcLen = src.length();
	size_t strMaxlen = maxLen - 1;
    size_t copyLen = min(srcLen, strMaxlen);
    std::copy_n(src.c_str(), copyLen, dest);
}

static std::vector<std::filesystem::path> ScanDirectory(const std::filesystem::path& inputPath) {
    std::vector<std::filesystem::path> files;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(inputPath)) {
        if (entry.is_regular_file()) {
            std::filesystem::path relativePath = std::filesystem::relative(entry.path(), inputPath);
            files.push_back(relativePath);
        }
    }

    std::sort(files.begin(), files.end());

    return files;
}

static std::vector<uint8_t> ReadFileContent(const std::filesystem::path& inputPath, const std::filesystem::path& relativePath) {
    std::filesystem::path fullPath = inputPath / relativePath;

    HANDLE hFile = CreateFile(fullPath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        throw std::runtime_error("Failed to open file: " + fullPath.string() + " Error: " + std::to_string(error));
    }

    LARGE_INTEGER fileSize;
    if (!GetFileSizeEx(hFile, &fileSize)) {
        DWORD error = GetLastError();
        CloseHandle(hFile);
        throw std::runtime_error("Failed to get file size: " + fullPath.string() + " Error: " + std::to_string(error));
    }

    std::vector<uint8_t> buffer(static_cast<size_t>(fileSize.QuadPart));

    DWORD bytesRead;
    if (!ReadFile(hFile, buffer.data(), static_cast<DWORD>(fileSize.QuadPart), &bytesRead, NULL) || bytesRead != fileSize.QuadPart) {
        DWORD error = GetLastError();
        CloseHandle(hFile);
        throw std::runtime_error("Failed to read file: " + fullPath.string() + " Error: " + std::to_string(error));
    }

    CloseHandle(hFile);
    return buffer;
}

static void WriteHeader(std::ofstream& outputFile, uint32_t fileCount) {
    Arc20Header header;
    std::fill_n(header.magic, 12, 0);
    std::copy_n("BURIKO ARC20", 12, header.magic);
    header.fileCount = fileCount;

    outputFile.write(reinterpret_cast<char*>(&header), sizeof(header));
}

static std::streampos WriteIndexPlaceholder(std::ofstream& outputFile, uint32_t fileCount) {
    std::streampos indexStart = outputFile.tellp();
    for (uint32_t i = 0; i < fileCount; ++i) {
        Arc20IndexEntry entry;
        std::fill_n(entry.filename, 0x60, 0);
        entry.offset = 0;
        entry.size = 0;
        std::fill_n(entry.padding, 0x18, 0);
        outputFile.write(reinterpret_cast<char*>(&entry), sizeof(entry));
    }

    return indexStart;
}

static void FillIndexTable(std::ofstream& outputFile,
    std::streampos indexStart,
    const std::vector<Arc20IndexEntry>& indexEntries) {
    std::streampos currentPos = outputFile.tellp();

    outputFile.seekp(indexStart);
    for (const auto& entry : indexEntries) {
        outputFile.write(reinterpret_cast<const char*>(&entry), sizeof(entry));
    }

    outputFile.seekp(currentPos);
}

static uint32_t WriteFileData(std::ofstream& outputFile, const std::vector<uint8_t>& data) {
    uint32_t offset = static_cast<uint32_t>(outputFile.tellp());
    outputFile.write(reinterpret_cast<const char*>(data.data()), data.size());
    return offset;
}

void Pack(const std::string& inputPath, std::ofstream& outputStream) {
    std::filesystem::path inputDir(inputPath);

    if (!std::filesystem::exists(inputDir) || !std::filesystem::is_directory(inputDir)) {
        throw std::runtime_error("Invalid input directory: " + inputPath);
    }

    std::vector<std::filesystem::path> files = ScanDirectory(inputDir);

    if (files.empty()) {
        throw std::runtime_error("No files found in input directory");
    }

    std::cout << "Found " << files.size() << " files to pack\n";


    WriteHeader(outputStream, static_cast<uint32_t>(files.size()));
    std::cout << "Header written\n";

    std::streampos indexStart = WriteIndexPlaceholder(outputStream, static_cast<uint32_t>(files.size()));
    std::cout << "Index placeholder written at: " << indexStart << "\n";

    std::vector<Arc20IndexEntry> indexEntries;

    for (size_t i = 0; i < files.size(); ++i) {
        const std::filesystem::path& relativePath = files[i];

        std::vector<uint8_t> fileData = ReadFileContent(inputDir, relativePath);
        Arc20IndexEntry entry;
        std::fill_n(reinterpret_cast<char*>(&entry), sizeof(entry), 0);

        std::string pathStr = relativePath.generic_string();
        CopyToFixedBuffer(entry.filename, pathStr, 0x60);
        entry.size = static_cast<uint32_t>(fileData.size());
        entry.offset = WriteFileData(outputStream, fileData);
        indexEntries.push_back(entry);

        std::cout << "Packed: " << pathStr << " (" << entry.size << " bytes, offset: " << entry.offset << ")\n";
    }

    FillIndexTable(outputStream, indexStart, indexEntries);
    std::cout << "Index table filled\n";
    std::cout << "Packing completed!" << std::endl;
}
