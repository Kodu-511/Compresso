#include "core/Extractor.h"

#include <fstream>
#include <stdexcept>

#include "core/ArchiveFormat.h"
#include "core/BlockCodec.h"
#include "ds/DynamicArray.h"
#include "ds/Graph.h"
#include "ds/HashMap.h"
#include "ds/LinkedList.h"
#include "ds/NaryTree.h"
#include "utils/CRC32.h"
#include "utils/FileUtils.h"

using ArchiveFormat::BlockHeader;
using ArchiveFormat::Entry;
using ArchiveFormat::NoParent;
using ArchiveFormat::RawEntry;

typedef NaryTree<Entry> FileTree;
typedef FileTree::Node TreeNode;

namespace {

void validateEntries(const DynamicArray<RawEntry>& raw) {
    size_t roots = 0;
    for (size_t i = 0; i < raw.size(); ++i) {
        const RawEntry& item = raw[i];
        if (!ArchiveFormat::isSafeName(item.entry.name)) {
            throw std::runtime_error("archive contains an unsafe name");
        }
        if (item.parent == NoParent) {
            ++roots;
        } else {
            if (item.parent >= raw.size() || !raw[item.parent].entry.isDirectory) {
                throw std::runtime_error("corrupt archive: bad folder tree");
            }
        }
    }
    if (roots != 1) throw std::runtime_error("corrupt archive: bad folder tree");
}

LinkedList<size_t> buildTree(const DynamicArray<RawEntry>& raw, FileTree& tree,
                             DynamicArray<TreeNode*>& nodes) {
    Graph graph(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i].parent != NoParent) graph.addEdge(raw[i].parent, i);
    }

    LinkedList<size_t> order;
    if (!graph.topologicalSort(order)) {
        throw std::runtime_error("corrupt archive: folder tree has a cycle");
    }

    nodes.resize(raw.size());
    for (size_t index : order) {
        const RawEntry& item = raw[index];
        if (item.parent == NoParent) {
            nodes[index] = tree.setRoot(item.entry);
        } else {
            nodes[index] = tree.addChild(nodes[item.parent], item.entry);
        }
    }
    return order;
}

}

ExtractStats Extractor::extract(const std::string& archivePath, const std::string& outputDir) {
    std::ifstream archive(archivePath, std::ios::binary);
    if (!archive) throw std::runtime_error("cannot open archive: " + archivePath);

    DynamicArray<RawEntry> raw = ArchiveFormat::readHeader(archive);
    validateEntries(raw);

    FileTree tree;
    DynamicArray<TreeNode*> nodes;
    LinkedList<size_t> order = buildTree(raw, tree, nodes);

    DynamicArray<std::string> paths(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        LinkedList<Entry> trail = tree.pathTo(nodes[i]);
        std::string path = outputDir;
        for (const Entry& step : trail) path = FileUtils::joinPath(path, step.name);
        paths[i] = path;
    }

    size_t rootIndex = order.front();
    if (FileUtils::kindOf(paths[rootIndex]) != FileUtils::Kind::Missing) {
        throw std::runtime_error("already exists: " + paths[rootIndex]);
    }

    ExtractStats stats;
    FileUtils::makeDirectories(outputDir);
    for (size_t index : order) {
        if (raw[index].entry.isDirectory) {
            FileUtils::makeDirectories(paths[index]);
            ++stats.folders;
        } else {
            std::ofstream created(paths[index], std::ios::binary | std::ios::trunc);
            if (!created) throw std::runtime_error("cannot create file: " + paths[index]);
            ++stats.files;
        }
    }

    HashMap<uint32_t, uint64_t> written;
    std::fstream current;
    size_t currentEntry = static_cast<size_t>(-1);
    ByteBuffer payload;
    ByteBuffer decoded;
    BlockHeader header;

    while (ArchiveFormat::readBlock(archive, header, payload)) {
        if (header.entry >= raw.size() || raw[header.entry].entry.isDirectory) {
            throw std::runtime_error("corrupt archive: block points to a bad entry");
        }
        uint64_t fileSize = raw[header.entry].entry.size;
        if (header.offset > fileSize || header.rawSize > fileSize - header.offset) {
            throw std::runtime_error("corrupt archive: block is out of range");
        }

        BlockCodec::decode(header.method, payload.data(), payload.size(), header.rawSize, decoded);
        if (decoded.size() != header.rawSize ||
            CRC32::compute(decoded.data(), decoded.size()) != header.crc) {
            throw std::runtime_error("checksum mismatch in " + paths[header.entry]);
        }

        if (header.entry != currentEntry) {
            current.close();
            current.clear();
            current.open(paths[header.entry], std::ios::in | std::ios::out | std::ios::binary);
            if (!current) throw std::runtime_error("cannot write file: " + paths[header.entry]);
            currentEntry = header.entry;
        }
        current.seekp(static_cast<std::streamoff>(header.offset));
        current.write(reinterpret_cast<const char*>(decoded.data()),
                      static_cast<std::streamsize>(decoded.size()));
        if (!current) throw std::runtime_error("failed to write " + paths[header.entry]);

        written[header.entry] += header.rawSize;
        stats.bytes += header.rawSize;
    }
    current.close();

    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i].entry.isDirectory) continue;
        const uint64_t* got = written.find(static_cast<uint32_t>(i));
        uint64_t total = got == nullptr ? 0 : *got;
        if (total != raw[i].entry.size) {
            throw std::runtime_error("archive is missing data for " + paths[i]);
        }
    }
    return stats;
}
