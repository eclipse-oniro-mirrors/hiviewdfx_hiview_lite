/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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
 * @file file_ex.h
 *
 * @brief small设备适配：c_utils file_ex.h 的轻量替代实现（header-only）。
 *
 * small设备裁剪了 c_utils 依赖，但 standard hiview 的 base/utility/file_util.cpp
 * 调用 OHOS::LoadStringFromFile/SaveStringToFile/FileExists 等函数。
 * 本头文件提供与 c_utils 相同语义的最小实现，仅依赖 POSIX 接口，无链接依赖。
 * include 路径经 hiview_base_config 的 $hiview_root/small 注入。
 */
#ifndef HIVIEW_SMALL_FILE_EX_H
#define HIVIEW_SMALL_FILE_EX_H

#include <fcntl.h>
#include <iterator>
#include <string>
#include <unistd.h>
#include <vector>

namespace OHOS {

constexpr int MAX_FILE_LENGTH = 32 * 1024 * 1024;

inline bool LoadStringFromFile(const std::string& filePath, std::string& content)
{
    int fd = open(filePath.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return false;
    }
    const off_t fileLength = lseek(fd, 0, SEEK_END);
    if (fileLength < 0 || fileLength > MAX_FILE_LENGTH) {
        close(fd);
        return false;
    }
    if (fileLength == 0) {
        close(fd);
        content.clear();
        return true;
    }
    content.resize(fileLength);
    if (lseek(fd, 0, SEEK_SET) == -1) {
        close(fd);
        return false;
    }
    const ssize_t len = read(fd, content.data(), fileLength);
    close(fd);
    if (len != fileLength) {
        return false;
    }
    return true;
}

inline bool LoadStringFromFd(int fd, std::string& content)
{
    if (fd <= 0) {
        return false;
    }
    const off_t fileLength = lseek(fd, 0, SEEK_END);
    if (fileLength < 0 || fileLength > MAX_FILE_LENGTH) {
        return false;
    }
    if (fileLength == 0) {
        content.clear();
        return true;
    }
    content.resize(fileLength);
    if (lseek(fd, 0, SEEK_SET) == -1) {
        return false;
    }
    const ssize_t len = read(fd, content.data(), fileLength);
    if (len != fileLength) {
        return false;
    }
    return true;
}

inline bool SaveStringToFile(const std::string& filePath, const std::string& content, bool truncated = true)
{
    if (content.empty()) {
        return true;
    }
    int flags = O_WRONLY | O_CREAT | O_CLOEXEC;
    flags |= truncated ? O_TRUNC : O_APPEND;
    int fd = open(filePath.c_str(), flags, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
    if (fd < 0) {
        return false;
    }
    const ssize_t len = write(fd, content.c_str(), content.length());
    close(fd);
    return len == static_cast<ssize_t>(content.length());
}

inline bool SaveStringToFd(int fd, const std::string& content)
{
    if (fd <= 0 || content.empty()) {
        return fd > 0;
    }
    const ssize_t len = write(fd, content.c_str(), content.length());
    return len == static_cast<ssize_t>(content.length());
}

inline bool LoadBufferFromFile(const std::string& filePath, std::vector<char>& content)
{
    int fd = open(filePath.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return false;
    }
    const off_t fileLength = lseek(fd, 0, SEEK_END);
    if (fileLength < 0 || fileLength > MAX_FILE_LENGTH) {
        close(fd);
        return false;
    }
    content.resize(fileLength);
    if (lseek(fd, 0, SEEK_SET) == -1) {
        close(fd);
        return false;
    }
    const ssize_t len = read(fd, content.data(), fileLength);
    close(fd);
    if (len != fileLength) {
        return false;
    }
    return true;
}

inline bool FileExists(const std::string& fileName)
{
    return (access(fileName.c_str(), F_OK) == 0);
}

} // namespace OHOS

#endif // HIVIEW_SMALL_FILE_EX_H
