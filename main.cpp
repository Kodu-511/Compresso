#include <iomanip>
#include <iostream>
#include <string>

#include "core/Compressor.h"
#include "core/Extractor.h"
#include "utils/FileUtils.h"

namespace {

void printUsage() {
    std::cerr << "usage:\n"
              << "  compresso c <file-or-folder> [archive-or-folder]\n"
              << "  compresso x <archive> [output-folder]\n";
}

std::string chooseArchivePath(const std::string& input, int argc, char** argv) {
    std::string name = FileUtils::baseName(input) + ".cmp";
    if (argc < 4) return name;
    std::string target = argv[3];
    if (FileUtils::kindOf(target, true) == FileUtils::Kind::Directory) {
        return FileUtils::joinPath(target, name);
    }
    return target;
}

}

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) {
        printUsage();
        return 1;
    }

    std::string mode = argv[1];
    try {
        if (mode == "c") {
            std::string archivePath = chooseArchivePath(argv[2], argc, argv);
            Compressor compressor;
            CompressStats stats = compressor.compress(argv[2], archivePath);
            std::cout << "compressed " << stats.files << " file(s), " << stats.folders
                      << " folder(s)\n"
                      << stats.originalBytes << " bytes -> " << stats.archiveBytes << " bytes";
            if (stats.originalBytes > 0) {
                double ratio = 100.0 * static_cast<double>(stats.archiveBytes) /
                               static_cast<double>(stats.originalBytes);
                std::cout << " (" << std::fixed << std::setprecision(1) << ratio << "%)";
            }
            std::cout << "\nsaved to " << archivePath << '\n';
        } else if (mode == "x") {
            std::string outputDir = argc == 4 ? argv[3] : ".";
            Extractor extractor;
            ExtractStats stats = extractor.extract(argv[2], outputDir);
            std::cout << "extracted " << stats.files << " file(s), " << stats.folders
                      << " folder(s), " << stats.bytes << " bytes\n"
                      << "saved to " << outputDir << '\n'
                      << "removed " << argv[2] << '\n';
        } else {
            printUsage();
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
