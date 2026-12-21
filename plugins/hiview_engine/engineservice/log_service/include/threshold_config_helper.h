/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#ifndef THRESHOLD_CONFIG_HELPER_H
#define THRESHOLD_CONFIG_HELPER_H

#include <map>
#include <shared_mutex>
#include <string>
#include <vector>
#include "cJSON.h"

namespace OHOS::HiviewDFX {
class ThresholdConfigHelper {
public:
    ThresholdConfigHelper();
    void ReInitConfig();
    int64_t GetMaxTotalSize();
    int64_t GetDailySize(const std::string& domain);
    int64_t GetWeeklySize(const std::string& domain);
    int64_t GetMaxPackSize();

private:
    void InitConfig();
    cJSON* LoadBasicConfig(cJSON* config);
    void LoadDomainConfig(cJSON* config);
    std::string GetVersionRunMode();

private:
    int64_t maxTotalSize_ = 0;
    int64_t maxPackSize_ = 0;
    int64_t commonDailySize_ = 0;
    std::map<std::string, int64_t> dailySizeMap_; // maxDailySize for different domain
    std::map<std::string, int64_t> weeklySizeMap_;  // maxWeeklySize for different domain
    std::shared_mutex configMutex_;
};
} // OHOS::HiviewDFX
#endif // THRESHOLD_CONFIG_HELPER_H
