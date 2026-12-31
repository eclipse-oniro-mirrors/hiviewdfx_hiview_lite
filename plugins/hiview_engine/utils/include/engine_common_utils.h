/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: hiview engine common utils (small device trimmed version)
 * Create: 2025-04-08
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

#ifndef HIVNEW_ENGINE_COMMON_UTILS_H
#define HIVNEW_ENGINE_COMMON_UTILS_H

#include <list>
#include <string>

namespace OHOS::HiviewDFX {
struct AgeFileInfo {
    std::string path;
    uint64_t size;
    time_t modifyTime;
};

class EngineCommonUtils {
public:
    static bool GetCurrentUserId(int &userId);
    static void CollectFilesInfo(std::list<AgeFileInfo>& filesInfo, const std::string& path, uint64_t& totalSize);

private:
    EngineCommonUtils() = default;
    ~EngineCommonUtils() = default;
};
} // OHOS::HiviewDFX
#endif // HIVNEW_ENGINE_COMMON_UTILS_H
