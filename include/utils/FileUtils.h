#pragma once

#include <cstdint>
#include <string>

#include "ds/DynamicArray.h"

namespace FileUtils {

enum class Kind { Missing, File, Directory, Symlink, Other };

Kind kindOf(const std::string& path, bool followLinks = false);
uint64_t fileSize(const std::string& path);
std::string baseName(const std::string& path);
std::string absolutePath(const std::string& path);
std::string joinPath(const std::string& directory, const std::string& name);
std::string extensionOf(const std::string& name);
void makeDirectories(const std::string& path);
void truncateFile(const std::string& path, uint64_t size);
void removeFile(const std::string& path);
DynamicArray<std::string> listDirectory(const std::string& path);

}