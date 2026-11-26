/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
 * Description: traffic database util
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

// 裁剪说明：standard的traffic_database_helper.cpp使用NativeRdb持久化流量统计，
// small设备裁剪native_rdb部件。本文件保留对外接口语义（InitDbHelper/GetUsedTraffic/
// UpdateUsedTraffic等），存储实现委托给db/small/traffic_db_file.cpp
// 的JSON文件存储。文件保持 .db 后缀（traffic_control.db）。

#include "traffic_database_helper.h"

#include <cinttypes>

#include "file_util.h"
#include "hiview_logger.h"
#include "traffic_db_file.h"

namespace {
constexpr char DB_FILE_NAME[] = "traffic_control.db";
}

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("Traffic-Database-Helper");

std::string GetDbFilePath(const std::string& dirPath)
{
    return FileUtil::IncludeTrailingPathDelimiter(dirPath).append(DB_FILE_NAME);
}

void TrafficDatabaseHelper::ExecuteDelayAction()
{
    // 文件存储无数据库连接，无需关闭动作
}

void TrafficDatabaseHelper::InitDbHelper(const std::string& path, int64_t date)
{
    HIVIEW_LOGI("enter InitDbHelper");
    dirPath_ = path;
    std::string dbFilePath = TrafficDbFile::Init(path);
    if (dbFilePath.empty()) {
        HIVIEW_LOGE("init error, null ptr");
        return;
    }
    int64_t dateInDb = 0;
    TrafficDbFile::GetDate(dbFilePath, dateInDb);
    if (dateInDb != 0) {
        trafficDate_ = dateInDb;
    } else {
        TrafficDbFile::UpdateDate(dbFilePath, date);
        RemoveWeeklyDomainRecords();
        RemoveDailyDomainRecords();
        trafficDate_ = date;
    }
}

void TrafficDatabaseHelper::UpdateDateInDb(int64_t today)
{
    std::string dbFilePath = GetDbFilePath(dirPath_);
    if (!TrafficDbFile::UpdateDate(dbFilePath, today)) {
        HIVIEW_LOGE("update date error");
        return;
    }
    trafficDate_ = today;
    HIVIEW_LOGI("update date %{public}" PRId64, trafficDate_);
}

bool TrafficDatabaseHelper::GetUsedTraffic(const std::string& domain, int64_t& dailyTraffic, int64_t& weeklyTraffic,
    int& currentCount, int64_t& todayUsed)
{
    if (dirPath_.empty()) {
        HIVIEW_LOGE("update traffic error, null ptr");
        return false;
    }
    TrafficUsed used;
    if (!TrafficDbFile::GetUsedTraffic(GetDbFilePath(dirPath_), domain, used)) {
        return false;
    }
    dailyTraffic = used.dailyUsed;
    weeklyTraffic = used.weeklyUsed;
    currentCount = used.count;
    todayUsed = used.todayUsed;
    return true;
}

void TrafficDatabaseHelper::UpdateUsedTraffic(const std::string& domain, int64_t dailySize, int64_t weelySize)
{
    if (dirPath_.empty()) {
        HIVIEW_LOGE("update traffic error, null ptr");
        return;
    }
    std::string dbFilePath = GetDbFilePath(dirPath_);
    int64_t dailyTraffic = 0;
    int64_t weeklyTraffic = 0;
    int currentCount = 0;
    int64_t todayUsed = 0;
    bool trafficDataExist = GetUsedTraffic(domain, dailyTraffic, weeklyTraffic, currentCount, todayUsed);
    HIVIEW_LOGI("before: domain:%{public}s, daily:%{public}" PRId64 ", weekly:%{public}" PRId64
        ", count:%{public}d, used:%{public}" PRId64 "",
        domain.c_str(), dailyTraffic, weeklyTraffic, currentCount, todayUsed);
    dailyTraffic += dailySize;
    weeklyTraffic += weelySize;
    currentCount += 1;
    todayUsed += (dailySize + weelySize);
    if (!TrafficDbFile::UpdateUsedTraffic(dbFilePath, domain, dailyTraffic, weeklyTraffic, currentCount, todayUsed)) {
        HIVIEW_LOGE("failed to update traffic, domain=%{public}s", domain.c_str());
        return;
    }
    HIVIEW_LOGI("after: domain:%{public}s, daily:%{public}" PRId64 ", weekly:%{public}" PRId64
        ", count:%{public}d, used:%{public}" PRId64 "",
        domain.c_str(), dailyTraffic, weeklyTraffic, currentCount, todayUsed);
}

void TrafficDatabaseHelper::RemoveDailyDomainRecords()
{
    HIVIEW_LOGI("enter RemoveDailyDomainRecords");
    if (dirPath_.empty()) {
        HIVIEW_LOGE("remove records error, null ptr");
        return;
    }
    TrafficDbFile::RemoveDailyDomainRecords(GetDbFilePath(dirPath_));
}

void TrafficDatabaseHelper::RemoveWeeklyDomainRecords()
{
    HIVIEW_LOGI("enter RemoveWeeklyDomainRecords");
    if (dirPath_.empty()) {
        HIVIEW_LOGE("remove records error, null ptr");
        return;
    }
    TrafficDbFile::RemoveWeeklyDomainRecords(GetDbFilePath(dirPath_));
}

int64_t TrafficDatabaseHelper::GetDbDate() const
{
    return trafficDate_;
}

bool TrafficDatabaseHelper::GetDataEntries(std::vector<TrafficUsed>& entries)
{
    HIVIEW_LOGI("enter GetDataEntries");
    if (dirPath_.empty()) {
        HIVIEW_LOGE("get entries error, null ptr");
        return false;
    }
    return TrafficDbFile::GetDataEntries(GetDbFilePath(dirPath_), entries);
}
}
}
