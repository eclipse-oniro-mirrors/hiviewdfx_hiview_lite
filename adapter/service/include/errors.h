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
 * @file errors.h
 *
 * @brief small设备适配：c_utils errors.h 的轻量替代实现（header-only）。
 *
 * small设备裁剪了 c_utils 依赖，但 standard hiview 的 base 层源码使用
 * ErrCode/ERR_OK/SUCCEEDED/FAILED。本头文件提供与 c_utils 相同语义的最小定义，
 * 仅依赖 <cerrno>，无链接依赖。
 * include 路径经 hiview_base_config 的 $hiview_root/small 注入。
 */
#ifndef HIVIEW_SMALL_ERRORS_H
#define HIVIEW_SMALL_ERRORS_H

#include <cerrno>

namespace OHOS {

using ErrCode = int;

enum {
    ERR_OK                = 0,
    ERR_NO_MEMORY         = ENOMEM,
    ERR_INVALID_OPERATION = ENOSYS,
    ERR_INVALID_VALUE     = EINVAL,
    ERR_NAME_NOT_FOUND    = ENOENT,
    ERR_PERMISSION_DENIED = EPERM,
    ERR_NO_INIT           = ENODEV,
    ERR_ALREADY_EXISTS    = EEXIST,
    ERR_DEAD_OBJECT       = EPIPE,
    ERR_OVERFLOW          = EOVERFLOW,
    ERR_ENOUGH_DATA       = ENODATA,
    ERR_WOULD_BLOCK       = EWOULDBLOCK,
    ERR_TIMED_OUT         = ETIMEDOUT
};

inline bool SUCCEEDED(ErrCode errCode)
{
    return errCode == ERR_OK;
}

inline bool FAILED(ErrCode errCode)
{
    return errCode != ERR_OK;
}

} // namespace OHOS

#endif // HIVIEW_SMALL_ERRORS_H
