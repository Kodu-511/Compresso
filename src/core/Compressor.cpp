#include "core/Compressor.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

#include "core/ArchiveFormat.h"
#include "core/BlockCodec.h"
#include "ds/DynamicArray.h"
#include "ds/LinkedList.h"
#include "ds/NaryTree.h"
#include "ds/Queue.h"
#include "utils/CRC32.h"
#include "utils/FileUtils.h"
#include "utils/Sorting.h"

using ArchiveFormat::Entry;

typedef NaryTree<Entry> FileTree;
typedef FileTree::Node TreeNode;

namespace {

struct FileJob {
    TreeNode* node;
    std::string path;

    FileJob() : node(nullptr) {}
    FileJob(TreeNode* n, const std::string& p) : node(n), path(p) {}
};

struct FolderJob {
    TreeNode* node;
    std::string path;

    FolderJob(TreeNode* n, const std::string& p) : node(n), path(p) {}
};

struct BlockPlan {
    size_t job;
    uint64_t offset;
    uint32_t size;

    BlockPlan(size_t j, uint64_t o, uint32_t s) : job(j), offset(o), size(s) {}
};

struct JobOrder {
    bool operator()(const FileJob& a, const FileJob& b) const {
        std::string extA = FileUtils::extensionOf(a.node->data.name);
        std::string extB = FileUtils::extensionOf(b.node->data.name);
        if (extA != extB) return extA < extB;
        if (a.node->data.size != b.node->data.size) return a.node->data.size < b.node->data.size;
        return a.node->data.index < b.node->data.index;
    }
};

void collect(const std::string& inputPath, const std::string& archiveAbsolute, FileTree& tree,
             Queue<FileJob>& files) {
    FileUtils::Kind kind = FileUtils::kindOf(inputPath, true);
    if (kind != FileUtils::Kind::File && kind != FileUtils::Kind::Directory) {
        throw std::runtime_error("not a file or folder: " + inputPath);
    }

    std::string rootName = FileUtils::baseName(inputPath);
    if (!ArchiveFormat::isSafeName(rootName)) {
        throw std::runtime_error("cannot archive " + inputPath);
    }

    if (kind == FileUtils::Kind::File) {
        TreeNode* root = tree.setRoot(Entry(rootName, false, FileUtils::fileSize(inputPath)));
        files.enqueue(FileJob(root, inputPath));
        return;
    }

    TreeNode* root = tree.setRoot(Entry(rootName, true, 0));
    Queue<FolderJob> folders;
    folders.enqueue(FolderJob(root, inputPath));

    while (!folders.empty()) {
        FolderJob current = folders.dequeue();
        DynamicArray<std::string> names = FileUtils::listDirectory(current.path);
        for (size_t i = 0; i < names.size(); ++i) {
            std::string childPath = FileUtils::joinPath(current.path, names[i]);
            if (FileUtils::absolutePath(childPath) == archiveAbsolute) continue;
            if (!ArchiveFormat::isSafeName(names[i])) {
                std::cerr << "skipping (unsupported name): " << childPath << '\n';
                continue;
            }
            FileUtils::Kind childKind = FileUtils::kindOf(childPath);
            if (childKind == FileUtils::Kind::Directory) {
                TreeNode* child = tree.addChild(current.node, Entry(names[i], true, 0));
                folders.enqueue(FolderJob(child, childPath));
            } else if (childKind == FileUtils::Kind::File) {
                TreeNode* child =
                    tree.addChild(current.node, Entry(names[i], false, FileUtils::fileSize(childPath)));
                files.enqueue(FileJob(child, childPath));
            } else {
                std::cerr << "skipping (not a regular file or folder): " << childPath << '\n';
            }
        }
    }
}

}

CompressStats Compressor::compress(const std::string& inputPath, const std::string& archivePath) {
    FileTree tree;
    Queue<FileJob> found;
    collect(inputPath, FileUtils::absolutePath(archivePath), tree, found);
    ArchiveFormat::assignIndexes(tree);

    CompressStats stats;
    tree.preorder([&stats](TreeNode* node) {
        if (node->data.isDirectory) {
            ++stats.folders;
        } else {
            ++stats.files;
        }
    });

    DynamicArray<FileJob> jobs;
    while (!found.empty()) jobs.pushBack(found.dequeue());
    mergeSort(jobs.data(), jobs.size(), JobOrder());

    LinkedList<BlockPlan> plan;
    for (size_t j = 0; j < jobs.size(); ++j) {
        uint64_t size = jobs[j].node->data.size;
        for (uint64_t offset = 0; offset < size; offset += ArchiveFormat::BlockSize) {
            uint64_t left = size - offset;
            uint32_t chunk = left < ArchiveFormat::BlockSize ? static_cast<uint32_t>(left)
                                                             : ArchiveFormat::BlockSize;
            plan.pushBack(BlockPlan(j, offset, chunk));
        }
        stats.originalBytes += size;
    }

    std::ofstream out(archivePath, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("cannot create archive: " + archivePath);
    ArchiveFormat::writeHeader(out, tree);

    std::ifstream source;
    size_t openJob = static_cast<size_t>(-1);
    ByteBuffer raw;
    ByteBuffer payload;

    for (const BlockPlan& block : plan) {
        const std::string& path = jobs[block.job].path;
        if (block.job != openJob) {
            source.close();
            source.clear();
            source.open(path, std::ios::binary);
            if (!source) throw std::runtime_error("cannot read file: " + path);
            openJob = block.job;
        }

        source.seekg(static_cast<std::streamoff>(block.offset));
        raw.resize(block.size);
        source.read(reinterpret_cast<char*>(raw.data()), static_cast<std::streamsize>(block.size));
        if (static_cast<uint64_t>(source.gcount()) != block.size) {
            throw std::runtime_error("file changed while compressing: " + path);
        }

        ArchiveFormat::BlockHeader header;
        header.entry = jobs[block.job].node->data.index;
        header.offset = block.offset;
        header.rawSize = block.size;
        header.crc = CRC32::compute(raw.data(), raw.size());
        header.method = BlockCodec::encode(raw.data(), raw.size(), payload);
        header.payloadSize = static_cast<uint32_t>(payload.size());
        ArchiveFormat::writeBlock(out, header, payload.data());
    }

    out.flush();
    if (!out) throw std::runtime_error("failed to write archive: " + archivePath);
    stats.archiveBytes = static_cast<uint64_t>(out.tellp());
    return stats;
}
