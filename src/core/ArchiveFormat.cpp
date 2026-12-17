#include "core/ArchiveFormat.h"

#include <cstring>
#include <ios>
#include <istream>
#include <ostream>
#include <stdexcept>

namespace ArchiveFormat {

namespace {

const char Magic[4] = {'C', 'M', 'P', 'R'};
const uint8_t Version = 1;
const uint32_t MaxRawBlock = 1u << 24;

void writeBytes(std::ostream& out, const void* data, size_t count) {
    if (count == 0) return;
    out.write(static_cast<const char*>(data), static_cast<std::streamsize>(count));
    if (!out) throw std::runtime_error("failed to write archive");
}

void writeU8(std::ostream& out, uint8_t value) { writeBytes(out, &value, 1); }

void writeU16(std::ostream& out, uint16_t value) {
    uint8_t bytes[2];
    for (int i = 0; i < 2; ++i) bytes[i] = static_cast<uint8_t>(value >> (8 * i));
    writeBytes(out, bytes, 2);
}

void writeU32(std::ostream& out, uint32_t value) {
    uint8_t bytes[4];
    for (int i = 0; i < 4; ++i) bytes[i] = static_cast<uint8_t>(value >> (8 * i));
    writeBytes(out, bytes, 4);
}

void writeU64(std::ostream& out, uint64_t value) {
    uint8_t bytes[8];
    for (int i = 0; i < 8; ++i) bytes[i] = static_cast<uint8_t>(value >> (8 * i));
    writeBytes(out, bytes, 8);
}

void readBytes(std::istream& in, void* data, size_t count) {
    if (count == 0) return;
    in.read(static_cast<char*>(data), static_cast<std::streamsize>(count));
    if (static_cast<size_t>(in.gcount()) != count) {
        throw std::runtime_error("archive is truncated or corrupt");
    }
}

uint8_t readU8(std::istream& in) {
    uint8_t value;
    readBytes(in, &value, 1);
    return value;
}

uint16_t readU16(std::istream& in) {
    uint8_t bytes[2];
    readBytes(in, bytes, 2);
    uint16_t value = 0;
    for (int i = 0; i < 2; ++i) value = static_cast<uint16_t>(value | (bytes[i] << (8 * i)));
    return value;
}

uint32_t readU32(std::istream& in) {
    uint8_t bytes[4];
    readBytes(in, bytes, 4);
    uint32_t value = 0;
    for (int i = 0; i < 4; ++i) value |= static_cast<uint32_t>(bytes[i]) << (8 * i);
    return value;
}

uint64_t readU64(std::istream& in) {
    uint8_t bytes[8];
    readBytes(in, bytes, 8);
    uint64_t value = 0;
    for (int i = 0; i < 8; ++i) value |= static_cast<uint64_t>(bytes[i]) << (8 * i);
    return value;
}

}

bool isSafeName(const std::string& name) {
    if (name.empty() || name == "." || name == "..") return false;
    for (size_t i = 0; i < name.size(); ++i) {
        char c = name[i];
        if (c == '/' || c == '\\' || c == '\0') return false;
    }
    return true;
}

void assignIndexes(NaryTree<Entry>& tree) {
    uint32_t next = 0;
    tree.preorder([&next](NaryTree<Entry>::Node* node) { node->data.index = next++; });
}

void writeHeader(std::ostream& out, NaryTree<Entry>& tree) {
    if (tree.empty()) throw std::runtime_error("nothing to archive");
    assignIndexes(tree);

    writeBytes(out, Magic, 4);
    writeU8(out, Version);
    writeU32(out, static_cast<uint32_t>(tree.size()));

    tree.preorder([&out](NaryTree<Entry>::Node* node) {
        const Entry& entry = node->data;
        if (entry.name.size() > 65535) throw std::runtime_error("name too long: " + entry.name);
        writeU32(out, node->parent == nullptr ? NoParent : node->parent->data.index);
        writeU8(out, entry.isDirectory ? 1 : 0);
        writeU16(out, static_cast<uint16_t>(entry.name.size()));
        writeBytes(out, entry.name.data(), entry.name.size());
        if (!entry.isDirectory) writeU64(out, entry.size);
    });
}

DynamicArray<RawEntry> readHeader(std::istream& in) {
    char magic[4];
    readBytes(in, magic, 4);
    if (std::memcmp(magic, Magic, 4) != 0) throw std::runtime_error("not a Compresso archive");
    if (readU8(in) != Version) throw std::runtime_error("unsupported archive version");

    uint32_t count = readU32(in);
    if (count == 0) throw std::runtime_error("corrupt archive: no entries");

    DynamicArray<RawEntry> entries;
    for (uint32_t i = 0; i < count; ++i) {
        RawEntry raw;
        raw.parent = readU32(in);
        uint8_t type = readU8(in);
        if (type > 1) throw std::runtime_error("corrupt archive: bad entry type");
        raw.entry.isDirectory = (type == 1);
        uint16_t nameLength = readU16(in);
        raw.entry.name.resize(nameLength);
        if (nameLength > 0) readBytes(in, &raw.entry.name[0], nameLength);
        raw.entry.size = raw.entry.isDirectory ? 0 : readU64(in);
        raw.entry.index = i;
        entries.pushBack(std::move(raw));
    }
    return entries;
}

void writeBlock(std::ostream& out, const BlockHeader& header, const uint8_t* payload) {
    writeU32(out, header.entry);
    writeU64(out, header.offset);
    writeU32(out, header.rawSize);
    writeU32(out, header.payloadSize);
    writeU32(out, header.crc);
    writeU8(out, header.method);
    writeBytes(out, payload, header.payloadSize);
    writeU32(out, static_cast<uint32_t>(BlockHeaderSize + header.payloadSize + 4));
}

bool readBlock(std::istream& in, BlockHeader& header, ByteBuffer& payload) {
    if (in.peek() == std::istream::traits_type::eof()) return false;

    header.entry = readU32(in);
    header.offset = readU64(in);
    header.rawSize = readU32(in);
    header.payloadSize = readU32(in);
    header.crc = readU32(in);
    header.method = readU8(in);

    if (header.rawSize == 0 || header.rawSize > MaxRawBlock || header.payloadSize > MaxRawBlock) {
        throw std::runtime_error("corrupt archive: bad block header");
    }

    payload.resize(header.payloadSize);
    readBytes(in, payload.data(), header.payloadSize);

    uint32_t trailer = readU32(in);
    uint64_t expected = static_cast<uint64_t>(BlockHeaderSize) + header.payloadSize + 4;
    if (trailer != expected) throw std::runtime_error("corrupt archive: bad block trailer");
    return true;
}

bool readLastBlock(std::istream& in, uint64_t headerEnd, BlockHeader& header, ByteBuffer& payload) {
    in.clear();
    in.seekg(0, std::ios::end);
    if (!in) throw std::runtime_error("archive is truncated or corrupt");

    std::streamoff endPos = in.tellg();
    if (endPos < 0) throw std::runtime_error("archive is truncated or corrupt");
    uint64_t fileSize = static_cast<uint64_t>(endPos);

    if (fileSize < headerEnd) throw std::runtime_error("archive is truncated or corrupt");
    if (fileSize == headerEnd) return false;
    if (fileSize < headerEnd + 4) throw std::runtime_error("archive is truncated or corrupt");

    in.seekg(static_cast<std::streamoff>(fileSize - 4));
    if (!in) throw std::runtime_error("archive is truncated or corrupt");
    uint32_t trailer = readU32(in);

    uint64_t minBlock = static_cast<uint64_t>(BlockHeaderSize) + 4;
    uint64_t remaining = fileSize - headerEnd;
    if (trailer < minBlock || trailer > remaining) {
        throw std::runtime_error("corrupt archive: bad block trailer");
    }

    in.seekg(static_cast<std::streamoff>(fileSize - trailer));
    if (!in) throw std::runtime_error("archive is truncated or corrupt");
    if (!readBlock(in, header, payload)) {
        throw std::runtime_error("archive is truncated or corrupt");
    }

    uint64_t expected = static_cast<uint64_t>(BlockHeaderSize) + header.payloadSize + 4;
    if (trailer != expected) throw std::runtime_error("corrupt archive: bad block trailer");
    return true;
}

}
