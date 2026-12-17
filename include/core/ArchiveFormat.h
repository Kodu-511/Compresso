#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>

#include "core/BitIO.h"
#include "ds/DynamicArray.h"
#include "ds/NaryTree.h"

namespace ArchiveFormat {

const uint32_t BlockSize = 64 * 1024;
const uint32_t NoParent = 0xFFFFFFFFu;
const size_t BlockHeaderSize = 25;

struct Entry {
    std::string name;
    bool isDirectory;
    uint64_t size;
    uint32_t index;

    Entry() : isDirectory(false), size(0), index(0) {}
    Entry(const std::string& n, bool directory, uint64_t s)
        : name(n), isDirectory(directory), size(s), index(0) {}
};

struct RawEntry {
    Entry entry;
    uint32_t parent;

    RawEntry() : parent(NoParent) {}
};

struct BlockHeader {
    uint32_t entry;
    uint64_t offset;
    uint32_t rawSize;
    uint32_t payloadSize;
    uint32_t crc;
    uint8_t method;

    BlockHeader() : entry(0), offset(0), rawSize(0), payloadSize(0), crc(0), method(0) {}
};

bool isSafeName(const std::string& name);

void assignIndexes(NaryTree<Entry>& tree);
void writeHeader(std::ostream& out, NaryTree<Entry>& tree);
DynamicArray<RawEntry> readHeader(std::istream& in);

void writeBlock(std::ostream& out, const BlockHeader& header, const uint8_t* payload);
bool readBlock(std::istream& in, BlockHeader& header, ByteBuffer& payload);
bool readLastBlock(std::istream& in, uint64_t headerEnd, BlockHeader& header, ByteBuffer& payload);

}