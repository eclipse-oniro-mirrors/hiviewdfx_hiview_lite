/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
 * Description: threshold config helper
 * Create: 2024-12-11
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

#include "threshold_config_helper.h"

#include <mutex>

#include "hiview_config_util.h"
#include "hiview_logger.h"
#include "cjson_util.h"
#include "parameter_ex.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("Threshold-Config");
namespace {
constexpr char CONFIG_FILE_NAME[] = "storage_threshold.json";
constexpr char MAX_DAILY_SIZE[] = "maxDailySize";
constexpr char MAX_WEEKLY_SIZE[] = "weeklyExtraSize";
constexpr char MAX_TOTAL_SIZE[] = "maxTotalSize";
constexpr char MAX_PACK_SIZE[] = "maxPackSize";
constexpr char COMMON_DOMAIN[] = "common";
}

ThresholdConfigHelper::ThresholdConfigHelper()
{
    InitConfig();
}

void ThresholdConfigHelper::InitConfig()
{
    auto configFile = HiViewConfigUtil::GetConfigFilePath(CONFIG_FILE_NAME);
    HIVIEW_LOGI("load config:%{public}s", configFile.c_str());
    cJSON* root = CJsonUtil::ParseJsonRoot(configFile);
    if (root == nullptr) {
        HIVIEW_LOGE("init, parse json error");
        return;
    }
    const std::string versionRunMode = GetVersionRunMode();
    cJSON* jsonCommonDomain = nullptr;
    std::vector<std::string> versionsToLoad;
    if (versionRunMode == "factory") {
        versionsToLoad = {"beta", "factory"};
    } else {
        versionsToLoad = {versionRunMode};
    }

    for (const auto& version : versionsToLoad) {
        cJSON* vVersion = cJSON_GetObjectItem(root, version.c_str());
        if (vVersion != nullptr) {
            cJSON* commonDomain = LoadBasicConfig(vVersion);
            if (commonDomain == nullptr && versionRunMode != "factory") {
                HIVIEW_LOGE("failed to load jsonCommonDomain");
                cJSON_Delete(root);
                return;
            }
            if (commonDomain != nullptr) {
                jsonCommonDomain = commonDomain;
            }
            LoadDomainConfig(vVersion);
        } else if (version != "beta") {
            HIVIEW_LOGE("get %{public}s version failed.", version.c_str());
            cJSON_Delete(root);
            return;
        }
    }

    if (jsonCommonDomain == nullptr && versionRunMode == "factory") {
        HIVIEW_LOGE("failed to load jsonCommonDomain");
        dailySizeMap_.clear();
        weeklySizeMap_.clear();
        cJSON_Delete(root);
        return;
    }
    cJSON_Delete(root);
}

cJSON* ThresholdConfigHelper::LoadBasicConfig(cJSON* config)
{
    double jsonValue = 0.00;
    bool totalValueValid = CJsonUtil::GetNumberMemberValue(config, MAX_TOTAL_SIZE, jsonValue);
    maxTotalSize_ = totalValueValid ? static_cast<int64_t>(jsonValue) : 0;
    bool packValueValid = CJsonUtil::GetNumberMemberValue(config, MAX_PACK_SIZE, jsonValue);
    maxPackSize_ = packValueValid ? static_cast<int64_t>(jsonValue) : 0;
    cJSON* jsonCommonDomain = cJSON_GetObjectItem(config, COMMON_DOMAIN);
    if (jsonCommonDomain == nullptr) {
        HIVIEW_LOGE("get jsonCommonDomain failed.");
        return jsonCommonDomain;
    }
    bool commonValueValid = CJsonUtil::GetNumberMemberValue(jsonCommonDomain, MAX_DAILY_SIZE, jsonValue);
    commonDailySize_ = commonValueValid ? static_cast<int64_t>(jsonValue) : 0;
    return jsonCommonDomain;
}

void ThresholdConfigHelper::LoadDomainConfig(cJSON* config)
{
    cJSON* item = nullptr;
    cJSON_ArrayForEach(item, config) {
        if (item->string == nullptr) {
            continue;
        }
        std::string name(item->string);
        if (name == MAX_TOTAL_SIZE || name == MAX_PACK_SIZE || name == COMMON_DOMAIN) {
            continue;
        }
        double jsonValue = 0.00;
        bool dailyValueValid = CJsonUtil::GetNumberMemberValue(item, MAX_DAILY_SIZE, jsonValue);
        int64_t dailySize = dailyValueValid ? static_cast<int64_t>(jsonValue) : 0;
        dailySizeMap_[name] = (dailySize > 0) ? dailySize : 0;
        bool weeklyValueValid = CJsonUtil::GetNumberMemberValue(item, MAX_WEEKLY_SIZE, jsonValue);
        int64_t weeklySize = weeklyValueValid ? static_cast<int64_t>(jsonValue) : 0;
        weeklySizeMap_[name] = (weeklySize > 0) ? weeklySize : 0;
    }
}

std::string ThresholdConfigHelper::GetVersionRunMode()
{
    if (Parameter::IsFactoryMode()) {
        return "factory";
    }
    return Parameter::IsBetaVersion() ? "beta" : "commercial";
}

void ThresholdConfigHelper::ReInitConfig()
{
    std::unique_lock<std::shared_mutex> lock(configMutex_);
    dailySizeMap_.clear();
    weeklySizeMap_.clear();
    InitConfig();
}

int64_t ThresholdConfigHelper::GetMaxTotalSize()
{
    std::shared_lock<std::shared_mutex> lock(configMutex_);
    return maxTotalSize_;
}

int64_t ThresholdConfigHelper::GetMaxPackSize()
{
    std::shared_lock<std::shared_mutex> lock(configMutex_);
    return maxPackSize_;
}

int64_t ThresholdConfigHelper::GetDailySize(const std::string& domain)
{
    std::shared_lock<std::shared_mutex> lock(configMutex_);
    return (dailySizeMap_.find(domain) == dailySizeMap_.end()) ? commonDailySize_ : dailySizeMap_[domain];
}

int64_t ThresholdConfigHelper::GetWeeklySize(const std::string& domain)
{
    std::shared_lock<std::shared_mutex> lock(configMutex_);
    return (weeklySizeMap_.find(domain) == weeklySizeMap_.end()) ? 0 : weeklySizeMap_[domain];
}
}
}
