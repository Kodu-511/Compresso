#pragma once

#include <cstdint>
#include <string>

struct ExtractStats {
    uint32_t files;
    uint32_t folders;
    uint64_t bytes;

    ExtractStats() : files(0), folders(0), bytes(0) {}
};

class Extractor {
public:
    ExtractStats extract(const std::string& archivePath, const std::string& outputDir);
};