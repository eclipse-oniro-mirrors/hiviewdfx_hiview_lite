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

#ifndef HIVIEW_SMALL_BUNDLE_FRAMEWORK_BUNDLE_MGR_CLIENT_H
#define HIVIEW_SMALL_BUNDLE_FRAMEWORK_BUNDLE_MGR_CLIENT_H

#include <string>

/**
 * @brief small设备hiview的bundle_framework适配层。
 * small设备(liteos_a)无应用框架bundle_framework部件（设计文档【2B】§349：
 * bundle_framework裁剪）。hiview的privacy_controller仅用BundleMgrClient查询
 * 应用是否预装（IsPreInstallApp）。small设备无三方应用安装概念，
 * 该查询恒视为预装成功，以兼容hiview插件源码。
 */
namespace AppExecFwk {
struct BundleInfo {
    std::string bundleName;
};

enum class BundleFlag {
    GET_BUNDLE_INFO_EXCLUDE_EXT = 0,
};

namespace Constants {
constexpr int ALL_USERID = -1;
} // namespace Constants

class BundleMgrClient {
public:
    BundleMgrClient() = default;
    ~BundleMgrClient() = default;

    // small设备无应用框架，恒返回true（视为预装应用）
    bool GetBundleInfo(const std::string& bundleName, BundleFlag flag, BundleInfo& info, int userId)
    {
        (void)bundleName;
        (void)flag;
        info.bundleName = bundleName;
        (void)userId;
        return true;
    }
};
} // namespace AppExecFwk
#endif // HIVIEW_SMALL_BUNDLE_FRAMEWORK_BUNDLE_MGR_CLIENT_H
