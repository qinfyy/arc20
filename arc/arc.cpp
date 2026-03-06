#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <memory>
#include <algorithm>
#include <windows.h>

uint32_t ReadU32LittleEndian(std::istream& file) {
    uint32_t value;
    file.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

uint16_t ReadU16LittleEndian(std::istream& file) {
    uint16_t value;
    file.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

std::string readString(std::istream& file, size_t length) {
    std::vector<char> buffer(length);
    file.read(buffer.data(), length);
    return std::string(buffer.begin(), buffer.end());
}

// Function to parse ARC20 file header
void parseHeader(std::ifstream& file, uint32_t* fileCount) {
    // Read "BURIKO ARC20"
    std::string magic = readString(file, 12);
    if (magic != "BURIKO ARC20") {
        throw std::runtime_error("Invalid ARC20 header.");
    }

    // Get the file count
    *fileCount = ReadU32LittleEndian(file);
}

// Function to parse the index section of the ARC20 file
void parseIndex(std::ifstream& file, uint32_t fileCount, std::vector<std::string>& filenames,
    std::vector<uint32_t>& fileOffsets, std::vector<uint32_t>& fileSizes) {
    uint32_t indexSize = 0x80 * fileCount;
    uint32_t baseOffset = 0x10 + indexSize;

    for (uint32_t i = 0; i < fileCount; ++i) {
        std::string filename = readString(file, 0x60); // File name
        filenames.push_back(filename);

        fileOffsets.push_back(baseOffset + ReadU32LittleEndian(file));
        fileSizes.push_back(ReadU32LittleEndian(file));

        file.seekg(0x80 - 0x60 - 0x08, std::ios::cur); // Skip the unused part
    }
}

// Function to save the extracted file to disk
void saveFile(const std::string& outputPath, const std::string& filename, const std::vector<char>& data) {
    std::string fullPath = outputPath + "\\" + filename;
    HANDLE hFile = CreateFileA(fullPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hFile == INVALID_HANDLE_VALUE) {
        throw std::runtime_error("Failed to create output file: " + fullPath);
    }

    DWORD written = 0;
    BOOL result = WriteFile(hFile, data.data(), (DWORD)data.size(), &written, NULL);
    CloseHandle(hFile);
    if (!result || written != data.size()) {
        throw std::runtime_error("Failed to write file: " + fullPath);
    }
}

// Function to extract each file from the ARC20 archive
void extractFiles(std::ifstream& file, const std::vector<std::string>& filenames, const std::vector<uint32_t>& fileOffsets, const std::vector<uint32_t>& fileSizes, const std::string& outputPath) {
    for (size_t i = 0; i < filenames.size(); ++i) {
        std::string fileName = filenames[i];
        uint32_t offset = fileOffsets[i];
        uint32_t size = fileSizes[i];

        std::cout << "Extracting: " << fileName << " (" << size << " bytes)\n";

        // Seek to the file's starting position
        file.seekg(offset, std::ios::beg);
        std::vector<char> buffer(size);
        file.read(buffer.data(), size);

        // Save the extracted file
        saveFile(outputPath, fileName, buffer);
    }
}

int main() {
    try {
        std::string archiveFile = "D:\\Project\\pyarc\\system.arc"; // ARC20 file path
        std::string outputPath = "D:\\Project\\pyarc\\outout"; // ARC20 file path
        std::ifstream file(archiveFile, std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open file: " + archiveFile);
        }

        uint32_t fileCount;
        parseHeader(file, &fileCount);

        std::vector<std::string> filenames;
        std::vector<uint32_t> fileOffsets;
        std::vector<uint32_t> fileSizes;

        parseIndex(file, fileCount, filenames, fileOffsets, fileSizes);

        // Extract each file
        extractFiles(file, filenames, fileOffsets, fileSizes, outputPath);

        std::cout << "Extraction completed!" << std::endl;

        file.close();
    }
    catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << std::endl;
    }
    return 0;
}
