#include "utils/FileUtils.h"

#include <filesystem>
#include <stdexcept>
#include <system_error>

#include "utils/Sorting.h"

namespace fs = std::filesystem;

namespace FileUtils {

namespace {

struct NameOrder {
    bool operator()(const std::string& a, const std::string& b) const { return a < b; }
};

}

Kind kindOf(const std::string& path, bool followLinks) {
    std::error_code ec;
    fs::file_status status = followLinks ? fs::status(path, ec) : fs::symlink_status(path, ec);
    switch (status.type()) {
        case fs::file_type::regular:
            return Kind::File;
        case fs::file_type::directory:
            return Kind::Directory;
        case fs::file_type::symlink:
            return Kind::Symlink;
        case fs::file_type::not_found:
            return Kind::Missing;
        default:
            return Kind::Other;
    }
}

uint64_t fileSize(const std::string& path) {
    std::error_code ec;
    uintmax_t size = fs::file_size(path, ec);
    if (ec) throw std::runtime_error("cannot get size of " + path + ": " + ec.message());
    return static_cast<uint64_t>(size);
}

std::string baseName(const std::string& path) {
    fs::path p = fs::absolute(path).lexically_normal();
    if (!p.has_filename()) p = p.parent_path();
    return p.filename().string();
}

std::string absolutePath(const std::string& path) {
    return fs::absolute(path).lexically_normal().string();
}

std::string joinPath(const std::string& directory, const std::string& name) {
    return (fs::path(directory) / name).string();
}

std::string extensionOf(const std::string& name) {
    size_t dot = name.rfind('.');
    if (dot == std::string::npos || dot == 0) return std::string();
    return name.substr(dot);
}

void makeDirectories(const std::string& path) {
    std::error_code ec;
    fs::create_directories(path, ec);
    if (ec) throw std::runtime_error("cannot create folder " + path + ": " + ec.message());
}

void truncateFile(const std::string& path, uint64_t size) {
    std::error_code ec;
    fs::resize_file(path, size, ec);
    if (ec) throw std::runtime_error("cannot truncate file " + path + ": " + ec.message());
}

void removeFile(const std::string& path) {
    std::error_code ec;
    if (!fs::remove(path, ec) || ec) {
        throw std::runtime_error("cannot remove file " + path + ": " +
                                 (ec ? ec.message() : "file is missing"));
    }
}

DynamicArray<std::string> listDirectory(const std::string& path) {
    std::error_code ec;
    fs::directory_iterator it(path, ec);
    if (ec) throw std::runtime_error("cannot read folder " + path + ": " + ec.message());
    DynamicArray<std::string> names;
    fs::directory_iterator end;
    for (; it != end; it.increment(ec)) {
        names.pushBack(it->path().filename().string());
    }
    if (ec) throw std::runtime_error("cannot read folder " + path + ": " + ec.message());
    mergeSort(names.data(), names.size(), NameOrder());
    return names;
}

}
