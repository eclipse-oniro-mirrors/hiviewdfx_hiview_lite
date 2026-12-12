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
 * @file unique_fd.h
 *
 * @brief small设备适配：c_utils unique_fd.h 的轻量替代实现。
 *
 * small设备裁剪了 c_utils 依赖（hiview_lite/base/BUILD.gn hiview_base_small
 * 裁剪说明），但 standard hiview 的 base/event_loop.h/.cpp 使用 UniqueFd 管理
 * epoll/eventfd 句柄。此头文件提供与 c_utils 相同的最小 API 子集
 * （构造/Get/Reset/移动语义/RAII 析构），仅依赖 <unistd.h>，无链接依赖。
 * include 路径经 hiview_base_config 的 $hiview_root/small 注入。
 */
#ifndef HIVIEW_SMALL_UNIQUE_FD_H
#define HIVIEW_SMALL_UNIQUE_FD_H

#include <unistd.h>

namespace OHOS {

/**
 * @brief 管理文件描述符的 RAII 封装，对齐 c_utils UniqueFd 的语义。
 */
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

    UniqueFd(UniqueFd&& other) : fd_(other.fd_)
    {
        other.fd_ = -1;
    }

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

    int Release()
    {
        int tmp = fd_;
        fd_ = -1;
        return tmp;
    }

    void Reset(int fd = -1)
    {
        if (fd_ >= 0) {
            close(fd_);
        }
        fd_ = fd;
    }

    explicit operator bool() const
    {
        return fd_ >= 0;
    }

private:
    int fd_ = -1;
};
} // namespace OHOS

#endif // HIVIEW_SMALL_UNIQUE_FD_H
