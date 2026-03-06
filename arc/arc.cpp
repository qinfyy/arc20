#include <iostream>
#include <fstream>
#include "arc.h"

int main() {
    try {
        std::string archiveFile = "D:\\Project\\system.arc"; // ARC20 file path
        std::string outputPath = "D:\\Project\\output"; // ARC20 file path
        std::ifstream file(archiveFile, std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open file: " + archiveFile);
        }

		Unpack(file, outputPath);

        file.close();
    }
    catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << std::endl;
    }
    return 0;
}