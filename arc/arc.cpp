#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <memory>
#include <algorithm>

// Helper function to read binary data
template <typename T>
T readValue(std::ifstream& file) {
    T value;
    file.read(reinterpret_cast<char*>(&value), sizeof(T));
    return value;
}

// Helper function to read string data with a fixed length
std::string readString(std::ifstream& file, size_t length) {
    std::vector<char> buffer(length);
    file.read(buffer.data(), length);
    return std::string(buffer.begin(), buffer.end());
}

// ARC20解包器主类
class Arc20Extractor {
public:
    Arc20Extractor(const std::string& filename) : filename_(filename) {
        file_.open(filename, std::ios::binary);
        if (!file_.is_open()) {
            throw std::runtime_error("Failed to open file: " + filename_);
        }
    }

    ~Arc20Extractor() {
        if (file_.is_open()) {
            file_.close();
        }
    }

    // 解包函数
    void extract() {
        // 解析文件头
        parseHeader();
        // 解析索引
        parseIndex();
        // 提取每个文件
        extractFiles();
    }

private:
    std::ifstream file_;
    std::string filename_;
    uint32_t fileCount_;
    std::vector<std::string> filenames_;
    std::vector<uint32_t> fileOffsets_;
    std::vector<uint32_t> fileSizes_;

    // 解析文件头
    void parseHeader() {
        // 读取前16字节
        uint32_t signature = readValue<uint32_t>(file_);
        if (signature != 0x49525542) { // "BURI" signature
            throw std::runtime_error("Invalid signature in ARC20 file.");
        }

        // 读取“KO ARC20”
        std::string header = readString(file_, 8);
        if (header != "KO ARC20") {
            throw std::runtime_error("Invalid ARC20 header.");
        }

        // 获取文件计数
        fileCount_ = readValue<uint32_t>(file_);
    }

    // 解析文件索引
    void parseIndex() {
        // 索引部分的大小
        uint32_t indexSize = 0x80 * fileCount_;
        uint32_t baseOffset = 0x10 + indexSize;

        for (uint32_t i = 0; i < fileCount_; ++i) {
            std::string filename = readString(file_, 0x60); // 文件名
            filenames_.push_back(filename);

            fileOffsets_.push_back(baseOffset + readValue<uint32_t>(file_));
            fileSizes_.push_back(readValue<uint32_t>(file_));

            file_.seekg(0x80 - 0x60 - 0x08, std::ios::cur); // 跳过未使用的部分
        }
    }

    // 解压每个文件
    void extractFiles() {
        for (size_t i = 0; i < filenames_.size(); ++i) {
            std::string fileName = filenames_[i];
            uint32_t offset = fileOffsets_[i];
            uint32_t size = fileSizes_[i];

            std::cout << "Extracting: " << fileName << " (" << size << " bytes)\n";

            // 跳到文件开始位置
            file_.seekg(offset, std::ios::beg);
            std::vector<char> buffer(size);
            file_.read(buffer.data(), size);

            // 保存文件
            saveFile(fileName, buffer);
        }
    }

    // 保存提取的文件
    void saveFile(const std::string& filename, const std::vector<char>& data) {
        std::ofstream outFile(filename, std::ios::binary);
        if (!outFile.is_open()) {
            throw std::runtime_error("Failed to create output file: " + filename);
        }

        outFile.write(data.data(), data.size());
        outFile.close();
    }
};

// 主程序
int main() {
    try {
        std::string archiveFile = "D:\\Games\\GalGames\\苍之彼方的四重奏\\data05000.arc"; // ARC20 文件路径
        Arc20Extractor extractor(archiveFile);
        extractor.extract();
        std::cout << "Extraction completed!" << std::endl;
    }
    catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << std::endl;
    }
    return 0;
}