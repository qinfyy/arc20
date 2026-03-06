#include <iostream>
#include <fstream>
#include <vector>
#include "arc20.h"

int main(int argc, char* argv[]) {

    std::string inputPath;
    std::string outputPath;
    bool doPack = false;
    bool doUnpack = false;
    std::vector<std::string> paths;

    //inputPath = "D:\\Project\\package\\system.arc";
    //outputPath = "D:\\Project\\package\\unpack";
    //doUnpack = true;

    std::cout << "arc20 Unpacker" << std::endl;

    if (inputPath.empty() && outputPath.empty())
    {
        const std::string helpText = "Usage: arcx [options] <input_path> <output_path>\n\n"
            "Options:\n"
            "  -p, --pack        Pack file\n"
            "  -u, --unpack      Unpack file\n"
            "  -h, --help        Show help info\n\n";

        if (argc == 1) {
            std::cout << helpText;
            return 0;
        }

        for (int i = 1; i < argc; i++)
        {
            std::string arg = argv[i];

            if (arg == "--help" || arg == "-h") {
                std::cout << helpText;
                return 0;
            }
            else if (arg == "--pack" || arg == "-p")
            {
                doPack = true;
            }
            else if (arg == "--unpack" || arg == "-u")
            {
                doUnpack = true;
            }
            else
            {
                paths.push_back(arg);
            }
        }

        if (doPack == doUnpack)
        {
            std::cerr << "必须指定 --pack 或 --unpack\n";
            return 1;
        }

        if (paths.size() < 2)
        {
            std::cerr << "需要 输入路径 和 输出路径\n";
            return 1;
        }

        inputPath = paths[0];
        outputPath = paths[1];
    }

    try {
        if (doUnpack)
        {
            std::ifstream inFile(inputPath, std::ios::binary);
            if (!inFile) {
                throw std::runtime_error("无法打开文件: " + inputPath);
            }

            Unpack(inFile, outputPath);
        }
        else if (doPack)
        {
            std::ofstream outFile(outputPath, std::ios::binary);
            if (!outFile)
            {
                throw std::runtime_error("无法打开输出文件: " + outputPath);
            }

			Pack(inputPath, outFile);
        }
    }
    catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << std::endl;
    }
    return 0;
}