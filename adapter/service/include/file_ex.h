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
 * @file file_ex.h
 *
 *
 */
#ifndef HIVIEW_SMALL_FILE_EX_H
#define HIVIEW_SMALL_FILE_EX_H

#include <cerrno>
#include <fcntl.h>
#include <string>
#include <unistd.h>

namespace OHOS {

constexpr int MAX_FILE_LENGTH = 32 * 1024 * 1024;

inline bool GetValidFileLength(int fd, off_t& fileLength)
{
    fileLength = lseek(fd, 0, SEEK_END);
    return (fileLength >= 0) && (fileLength <= MAX_FILE_LENGTH);
}

inline bool ReadFileRange(int fd, std::string& content, off_t fileLength)
{
    content.resize(fileLength);
    if (lseek(fd, 0, SEEK_SET) == -1) {
        return false;
    }
    const ssize_t len = read(fd, content.data(), fileLength);
    return len == fileLength;
}

inline bool LoadStringFromFd(int fd, std::string& content)
{
    off_t fileLength = 0;
    if ((fd <= 0) || !GetValidFileLength(fd, fileLength)) {
        return false;
    }
    if (fileLength == 0) {
        content.clear();
        return true;
    }
    return ReadFileRange(fd, content, fileLength);
}

inline bool LoadStringFromFile(const std::string& filePath, std::string& content)
{
    int fd = open(filePath.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return false;
    }
    bool ret = LoadStringFromFd(fd, content);
    close(fd);
    return ret;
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
    size_t total = 0;
    while (total < content.length()) {
        const ssize_t len = write(fd, content.c_str() + total, content.length() - total);
        if (len < 0) {
            if (errno == EINTR) {
                continue;
            }
            close(fd);
            return false;
        }
        total += static_cast<size_t>(len);
    }
    close(fd);
    return true;
}

inline bool SaveStringToFd(int fd, const std::string& content)
{
    if (fd <= 0 || content.empty()) {
        return fd > 0;
    }
    const ssize_t len = write(fd, content.c_str(), content.length());
    return len == static_cast<ssize_t>(content.length());
}

inline bool FileExists(const std::string& fileName)
{
    return (access(fileName.c_str(), F_OK) == 0);
}

} // namespace OHOS

#endif // HIVIEW_SMALL_FILE_EX_H
