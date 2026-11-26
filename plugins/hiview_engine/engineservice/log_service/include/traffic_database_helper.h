/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
 * Description: traffic database definition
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

#ifndef TRAFFIC_DATABASE_HELPER
#define TRAFFIC_DATABASE_HELPER

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "engine_delay_action.h"
#include "singleton.h"

namespace OHOS {
namespace HiviewDFX {
constexpr int DEFAULT_VALUE_INT = -1;

struct TrafficUsed {
    std::string domain;
    int64_t dailyUsed = 0;
    int64_t weeklyUsed = 0;
    int64_t todayUsed = 0;
    int count = 0;
};

class TrafficDatabaseHelper : public EngineDelayAction, public OHOS::Singleton<TrafficDatabaseHelper> {
public:
    TrafficDatabaseHelper() {}
    ~TrafficDatabaseHelper() {}

    void InitDbHelper(const std::string& path, int64_t date);
    bool GetUsedTraffic(const std::string& domain, int64_t& dailyTraffic, int64_t& weeklyTraffic, int& currentCount,
        int64_t& todayUsed);
    void UpdateDateInDb(int64_t today);
    void RemoveDailyDomainRecords();
    void RemoveWeeklyDomainRecords();
    int64_t GetDbDate() const;
    bool GetDataEntries(std::vector<TrafficUsed>& entries);
    void UpdateUsedTraffic(const std::string& domain, int64_t dailySize, int64_t weelySize);

private:
    void ExecuteDelayAction() override;

private:
    std::string dirPath_;
    std::mutex trafficDbMutex_;
    int64_t trafficDate_ = 0;
};
}
}
#endif
