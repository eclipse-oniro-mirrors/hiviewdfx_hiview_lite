/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: hiview engine utils implementation
 * Create: 2022-06-11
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

#ifndef HIVNEW_ENGINE_UTILS_H
#define HIVNEW_ENGINE_UTILS_H

#include <string>
#include <unordered_map>

namespace OHOS::HiviewDFX {
class EngineUtils {
public:
    static std::string GetLogPackTempDir();
    static void SplitParams(const std::string& param, std::unordered_map<std::string, std::string>& resultMap);
    static int64_t GetClockMilliSecond();
    static std::string GetFormatTime(const std::string& timestamp, bool isUtcTime, bool withMicroSecond);
    static std::string GetStringTime(time_t time, bool isUtcTime);
    static bool CreateDirWithLogGroup(const std::string& dir);

private:
    EngineUtils() = default;
    ~EngineUtils() = default;

    static bool IsValidNum(const std::string& value);
};
}
#endif
