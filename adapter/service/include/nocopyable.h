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
 * @file nocopyable.h
 *
 * @brief small设备适配：c_utils nocopyable.h 的轻量替代实现。
 *
 * small设备裁剪了 c_utils 依赖（hiview_lite/base/BUILD.gn hiview_base_small
 * 裁剪说明），但 standard hiview 的 base 层头文件大量使用 NoCopyable 基类与
 * singleton 宏。此头文件提供与 c_utils 相同语义的 NoCopyable，仅依赖标准库。
 * include 路径经 hiview_base_config 的 $hiview_root/small 注入。
 */
#ifndef HIVIEW_SMALL_NOCOPYABLE_H
#define HIVIEW_SMALL_NOCOPYABLE_H

namespace OHOS {

class NoCopyable {
public:
    NoCopyable() = default;
    virtual ~NoCopyable() = default;
    NoCopyable(const NoCopyable&) = delete;
    NoCopyable& operator=(const NoCopyable&) = delete;
    NoCopyable(NoCopyable&&) = delete;
    NoCopyable& operator=(NoCopyable&&) = delete;
};

} // namespace OHOS

#endif // HIVIEW_SMALL_NOCOPYABLE_H
