/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
 * Description: threshold manager head file
 * Author: dengchao
 * Create: 2022-06-07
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

#ifndef THRESHOLD_GUARD_H
#define THRESHOLD_GUARD_H

#include "singleton.h"

#include <atomic>
#include <map>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <vector>

#include "fault_log_pack_common_define.h"
#include "threshold_config_helper.h"

namespace OHOS {
namespace HiviewDFX {

class ThresholdGuard : public OHOS::Singleton<ThresholdGuard> {
public:
    ThresholdGuard();
    virtual ~ThresholdGuard() {}

    void Init();
    void ReInitConfig();
    bool CheckTrafficOverflow(FaultLogPack::FaultLogPackData& packData);
    std::string GenerateFaultZipFileName(const std::string& domain, const std::string& eventName,
        const std::string& hashcode, const int32_t uid);
    void CheckAfterPacking(FaultLogPack::FaultLogPackData& packData, const std::string& zipPath);

private:
    void ReportOverflow(const std::string& domain, const std::string& eventName);
    void RemoveIfOverflow(const std::string& finalPath);
    void ReportDailyTraffic();
    bool CheckWeeklyTrafficOverflow(const std::string& domain, int64_t weeklyTrafficUsed, const std::string& eventName,
        int64_t dailyTrafficUsed);
    std::string GetVersionTypeStr();
    bool InitDb();
    void BackUpInLogDir(const std::string &filePath);
    bool IsExceededMaxFileSize(const FaultLogPack::FaultLogPackData& packData);
    bool IsExceedeRemainTraffic(const FaultLogPack::FaultLogPackData& packData);
    void UpdateTraffic(const std::string &domain, int64_t usedTraffic);
    void GetRemainTraffic(const std::string &domain, int64_t& remainDailyTraffic, int64_t& remainWeeklyTraffic);
    void HandleDbDateError(int64_t today);
    void HandleNewDayTraffic(int64_t dbDate, int64_t today);

private:
    std::string basePath_;  // WORK_DIRECTORY/engine/
    std::vector<std::string> dailyTrafficOverflowDomains_; // record daily traffic overflow domains
    std::vector<std::string> trafficOverflowDomains_; // record traffic overflow domains
    std::mutex thresholdMutex_;
    ThresholdConfigHelper configHelper_;
};
}
}
#endif
