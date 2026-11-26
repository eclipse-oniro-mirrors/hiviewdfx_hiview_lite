/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: hiview engine utils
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

#include "engine_utils.h"

#include <ctime>
#include <sys/stat.h>
#include <unistd.h>

#include "file_util.h"
#include "hiview_logger.h"
#include "string_util.h"

namespace OHOS::HiviewDFX {
DEFINE_LOG_TAG("Engine-Utils");
namespace {
constexpr int TIME_MS_TO_S = 1000;
constexpr int TIMS_NS_TO_MS = 1000 * 1000;
constexpr int TIME_STRING_LENGTH = 80;
constexpr size_t TIME_MS_LENGTH = 3;
}

std::string EngineUtils::GetLogPackTempDir()
{
    return "/data/log/logpack/temp/";
}

std::string EngineUtils::GetStringTime(time_t time, bool isUtcTime)
{
    struct tm timeInfo;
    struct tm* timeResult = nullptr;
    if (isUtcTime) {
        timeResult = gmtime_r(&time, &timeInfo);
    } else {
        timeResult = localtime_r(&time, &timeInfo);
    }
    if (timeResult == nullptr) {
        HIVIEW_LOGI("GetStringTime timeInfo is null.");
        return "";
    }
    char timeString[TIME_STRING_LENGTH] = {0};
    (void)strftime(timeString, TIME_STRING_LENGTH, "%Y%m%d%H%M%S", &timeInfo);
    return std::string(timeString);
}

/*
 * Parse 'k=v;k=v;k=v' format string to <k,v> pair
 *
 * @param param strint in 'k=v;k=v;k=v' format
 * @param resultMap parsed resunt in <k,v> pair format
 */
void EngineUtils::SplitParams(const std::string& param, std::unordered_map<std::string, std::string>& resultMap)
{
    std::vector<std::string> splitResult;
    StringUtil::SplitStr(param, ";", splitResult);
    for (const std::string& pair : splitResult) {
        auto indexOfEqualSign = pair.find("=");
        if (indexOfEqualSign == std::string::npos) {
            continue;
        }
        std::string paramKey = pair.substr(0, indexOfEqualSign);
        std::string paramValue = pair.substr(indexOfEqualSign + 1);
        if (paramKey.empty() || paramValue.empty()) {
            continue;
        }
        resultMap.insert(std::pair<std::string, std::string>(paramKey, paramValue));
    }
}

int64_t EngineUtils::GetClockMilliSecond()
{
    struct timespec sysClock  = { 0, 0 };
    clock_gettime(CLOCK_MONOTONIC, &sysClock);
    return sysClock.tv_sec * TIME_MS_TO_S + sysClock.tv_nsec / TIMS_NS_TO_MS;
}

bool EngineUtils::IsValidNum(const std::string& value)
{
    if (value.empty()) {
        return false;
    }
    for (size_t i = 0; i < value.size(); ++i) {
        if (!isdigit(value[i])) {
            return false;
        }
    }
    return true;
}

std::string EngineUtils::GetFormatTime(const std::string& timestamp, bool isUtcTime, bool withMicroSecond)
{
    if (!IsValidNum(timestamp)) {
        HIVIEW_LOGI("invalid time: %{public}s", timestamp.c_str());
        return "";
    }
    if (withMicroSecond && timestamp.length() < TIME_MS_LENGTH) {
        HIVIEW_LOGI("invalid time length: %{public}s", timestamp.c_str());
        return "";
    }
    time_t tm = static_cast<time_t>(atol(timestamp.c_str()));
    std::string timeAppend = withMicroSecond ? timestamp.substr(timestamp.length() - TIME_MS_LENGTH) : "";
    return GetStringTime(tm / TIME_MS_TO_S, isUtcTime) + timeAppend;
}

bool EngineUtils::CreateDirWithLogGroup(const std::string& dir)
{
    if (!FileUtil::FileExists(dir) &&
        !FileUtil::ForceCreateDirectory(dir, FileUtil::FILE_PERM_770)) {
        HIVIEW_LOGE("create dir failed.");
        return false;
    }

    constexpr uint32_t LOG_GID = 1007;
    if (chown(dir.c_str(), -1, LOG_GID) != 0) {
        HIVIEW_LOGE("failed to change file owner.");
        return false;
    }
    return true;
}
} // OHOS::HiviewDFX
