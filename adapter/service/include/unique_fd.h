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
 * @file unique_fd.h
 *
 *
 */
#ifndef HIVIEW_SMALL_UNIQUE_FD_H
#define HIVIEW_SMALL_UNIQUE_FD_H

#include <unistd.h>

namespace OHOS {

class UniqueFd {
public:
    UniqueFd() : fd_(-1) {}

    explicit UniqueFd(int fd) : fd_(fd) {}

    ~UniqueFd()
    {
        Reset(-1);
    }

    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;

    UniqueFd& operator=(UniqueFd&& other)
    {
        if (this != &other) {
            Reset(other.fd_);
            other.fd_ = -1;
        }
        return *this;
    }

    int Get() const
    {
        return fd_;
    }

    void Reset(int fd = -1)
    {
        if (fd_ >= 0) {
            close(fd_);
        }
        fd_ = fd;
    }

private:
    int fd_ = -1;
};
} // namespace OHOS

#endif // HIVIEW_SMALL_UNIQUE_FD_H
