/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
 * Description: traffic database file storage (small adaptation)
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

#ifndef HIVIEW_ENGINE_TRAFFIC_DB_FILE_H
#define HIVIEW_ENGINE_TRAFFIC_DB_FILE_H

#include <string>
#include <vector>

#include "json/json.h"

#include "traffic_database_helper.h"

namespace OHOS {
namespace HiviewDFX {
// small设备：traffic_control.db由NativeRdb改为JSON文件存储（语义与standard一致）。
// 文件结构：
// {
//   "date": 2022010101,
//   "traffic": [{"domain":"common","daily_traffic":1000,"weekly_traffic":2000,"count":1,"today_used":1200}]
// }
class TrafficDbFile {
public:
    // 确保数据文件存在（目录不存在则创建）；返回文件路径
    static std::string Init(const std::string& dirPath);
    static bool GetDate(const std::string& dbFilePath, int64_t& date);
    static bool UpdateDate(const std::string& dbFilePath, int64_t date);
    static bool GetUsedTraffic(const std::string& dbFilePath, const std::string& domain, TrafficUsed& used);
    static bool UpdateUsedTraffic(const std::string& dbFilePath, const std::string& domain, int64_t dailySize,
        int64_t weeklySize, int count, int64_t todayUsed);
    static void RemoveDailyDomainRecords(const std::string& dbFilePath);
    static void RemoveWeeklyDomainRecords(const std::string& dbFilePath);
    static bool GetDataEntries(const std::string& dbFilePath, std::vector<TrafficUsed>& entries);

private:
    static bool Load(const std::string& dbFilePath, Json::Value& root);
    static bool Save(const std::string& dbFilePath, const Json::Value& root);
};
} // HiviewDFX
} // OHOS
#endif // HIVIEW_ENGINE_TRAFFIC_DB_FILE_H
