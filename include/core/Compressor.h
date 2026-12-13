#pragma once

#include <cstdint>
#include <string>

struct CompressStats {
    uint32_t files;
    uint32_t folders;
    uint64_t originalBytes;
    uint64_t archiveBytes;

    CompressStats() : files(0), folders(0), originalBytes(0), archiveBytes(0) {}
};

class Compressor {
public:
    CompressStats compress(const std::string& inputPath, const std::string& archivePath);
};