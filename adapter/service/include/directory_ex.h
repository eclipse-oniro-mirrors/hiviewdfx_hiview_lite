/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/**
 * @file directory_ex.h
 *
 *
 */
#ifndef HIVIEW_SMALL_DIRECTORY_EX_H
#define HIVIEW_SMALL_DIRECTORY_EX_H

#include <cstdint>
#include <dirent.h>
#include <limits.h>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

namespace OHOS {

inline std::string ExtractFilePath(const std::string& fileFullName)
{
    size_t pos = fileFullName.rfind("/");
    if (pos == std::string::npos) {
        return "";
    }
    return fileFullName.substr(0, pos + 1);
}

inline std::string ExtractFileName(const std::string& fileFullName)
{
    size_t pos = fileFullName.rfind("/");
    if (pos == std::string::npos) {
        return fileFullName;
    }
    return fileFullName.substr(pos + 1);
}

inline std::string ExtractFileExt(const std::string& fileName)
{
    std::string::size_type pos = fileName.rfind(".");
    if (pos == std::string::npos) {
        return "";
    }
    return std::string(fileName).substr(pos + 1, fileName.size());
}

inline std::string ExcludeTrailingPathDelimiter(const std::string& path)
{
    if (path.empty() || path.rfind("/") != path.size() - 1) {
        return path;
    }
    return path.substr(0, path.size() - 1);
}

inline std::string IncludeTrailingPathDelimiter(const std::string& path)
{
    if (path.empty()) {
        return "/";
    }
    if (path.rfind("/") != path.size() - 1) {
        return path + "/";
    }
    return path;
}

bool ForceRemoveDirectory(const std::string& path);

inline bool RemoveSingleEntry(const std::string& path, const std::string& name)
{
    std::string fullPath = path + "/" + name;
    struct stat st {};
    if ((name == "." || name == "..") || (lstat(fullPath.c_str(), &st) != 0)) {
        return true;
    }
    if (S_ISDIR(st.st_mode)) {
        return ForceRemoveDirectory(fullPath);
    }
    return (unlink(fullPath.c_str()) == 0);
}

inline bool RemoveEntriesInDir(DIR* dir, const std::string& path)
{
    struct dirent* ptr = nullptr;
    while ((ptr = readdir(dir)) != nullptr) {
        if (!RemoveSingleEntry(path, ptr->d_name)) {
            return false;
        }
    }
    return true;
}

inline bool ForceRemoveDirectory(const std::string& path)
{
    DIR* dir = opendir(path.c_str());
    if (dir == nullptr) {
        return (errno == ENOENT);
    }
    bool ret = RemoveEntriesInDir(dir, path);
    closedir(dir);
    return ret && (rmdir(path.c_str()) == 0);
}

uint64_t GetFolderSize(const std::string& path);

inline int64_t GetSingleEntrySize(const std::string& path, const std::string& name)
{
    std::string fullPath = path + "/" + name;
    struct stat st {};
    if ((name == "." || name == "..") || (lstat(fullPath.c_str(), &st) != 0)) {
        return -1;
    }
    if (S_ISDIR(st.st_mode)) {
        return static_cast<int64_t>(GetFolderSize(fullPath));
    }
    return static_cast<int64_t>(st.st_size);
}

inline void AccumulateEntrySizes(DIR* dir, const std::string& path, uint64_t& totalSize)
{
    struct dirent* ptr = nullptr;
    while ((ptr = readdir(dir)) != nullptr) {
        int64_t entrySize = GetSingleEntrySize(path, ptr->d_name);
        if (entrySize >= 0) {
            totalSize += static_cast<uint64_t>(entrySize);
        }
    }
}

inline uint64_t GetFolderSize(const std::string& path)
{
    DIR* dir = opendir(path.c_str());
    if (dir == nullptr) {
        return 0;
    }
    uint64_t totalSize = 0;
    AccumulateEntrySizes(dir, path, totalSize);
    closedir(dir);
    return totalSize;
}

inline bool ChangeModeDirectory(const std::string& path, const mode_t& mode)
{
    return (chmod(path.c_str(), mode) == 0);
}

inline bool PathToRealPath(const std::string& path, std::string& realPath)
{
    if (path.empty()) {
        return false;
    }
    char resolvedPath[PATH_MAX] = {0};
    if (realpath(path.c_str(), resolvedPath) == nullptr) {
        return false;
    }
    realPath = resolvedPath;
    return true;
}

} // namespace OHOS

#endif // HIVIEW_SMALL_DIRECTORY_EX_H
