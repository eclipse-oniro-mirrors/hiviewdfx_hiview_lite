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

// 裁剪说明：standard的traffic_database_helper.cpp使用NativeRdb持久化流量统计，
// small设备裁剪native_rdb部件。本文件为small适配实现：改用JSON文件存储，
// 语义与standard一致（date_table/traffic_table两张表映射为JSON对象数组，telemetry裁剪）。
// 文件名保持 .db 后缀（traffic_control.db），目录由ThresholdGuard::InitDb指定（WORK_DIRECTORY/tc_db/）。

#include "traffic_db_file.h"

#include <fstream>
#include <mutex>

#include "file_util.h"
#include "hiview_logger.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("TrafficDbFile");
namespace {
constexpr char DB_FILE_NAME[] = "traffic_control.db";
constexpr char JSON_DATE[] = "date";
constexpr char JSON_TRAFFIC[] = "traffic";
constexpr char FIELD_DOMAIN[] = "domain";
constexpr char FIELD_DAILY_USED_TRAFFIC[] = "daily_traffic";
constexpr char FIELD_WEEKLY_USED_TRAFFIC[] = "weekly_traffic";
constexpr char FIELD_TODAY_USED[] = "today_used";
constexpr char FIELD_COUNT[] = "count";

std::mutex g_trafficDbFileMutex;

int FindTrafficIndex(const Json::Value& traffic, const std::string& domain)
{
    for (Json::ArrayIndex i = 0; i < traffic.size(); ++i) {
        if (traffic[i][FIELD_DOMAIN].asString() == domain) {
            return static_cast<int>(i);
        }
    }
    return -1;
}
}

std::string TrafficDbFile::Init(const std::string& dirPath)
{
    if (dirPath.empty()) {
        return "";
    }
    std::string dbPath = FileUtil::IncludeTrailingPathDelimiter(dirPath).append(DB_FILE_NAME);
    std::lock_guard<std::mutex> lock(g_trafficDbFileMutex);
    Json::Value root;
    if (Load(dbPath, root)) {
        return dbPath;
    }
    root[JSON_DATE] = 0;
    root[JSON_TRAFFIC] = Json::Value(Json::arrayValue);
    if (!Save(dbPath, root)) {
        return "";
    }
    return dbPath;
}

bool TrafficDbFile::Load(const std::string& dbFilePath, Json::Value& root)
{
    std::ifstream fin(dbFilePath, std::ifstream::binary);
    if (!fin.is_open()) {
        return false;
    }
    Json::CharReaderBuilder jsonRBuilder;
    JSONCPP_STRING errs;
    if (!parseFromStream(jsonRBuilder, fin, &root, &errs)) {
        HIVIEW_LOGE("failed to parse traffic json, err=%{public}s", errs.c_str());
        return false;
    }
    return root.isObject();
}

bool TrafficDbFile::Save(const std::string& dbFilePath, const Json::Value& root)
{
    Json::StreamWriterBuilder builder;
    builder.settings_["indentation"] = "";
    std::string content = Json::writeString(builder, root);
    if (!FileUtil::SaveStringToFile(dbFilePath, content)) {
        HIVIEW_LOGE("failed to save traffic json, path=%{public}s", dbFilePath.c_str());
        return false;
    }
    return true;
}

bool TrafficDbFile::GetDate(const std::string& dbFilePath, int64_t& date)
{
    std::lock_guard<std::mutex> lock(g_trafficDbFileMutex);
    Json::Value root;
    if (!Load(dbFilePath, root)) {
        return false;
    }
    date = root[JSON_DATE].asInt64();
    return true;
}

bool TrafficDbFile::UpdateDate(const std::string& dbFilePath, int64_t date)
{
    std::lock_guard<std::mutex> lock(g_trafficDbFileMutex);
    Json::Value root;
    if (!Load(dbFilePath, root)) {
        return false;
    }
    root[JSON_DATE] = date;
    return Save(dbFilePath, root);
}

bool TrafficDbFile::GetUsedTraffic(const std::string& dbFilePath, const std::string& domain, TrafficUsed& used)
{
    std::lock_guard<std::mutex> lock(g_trafficDbFileMutex);
    Json::Value root;
    if (!Load(dbFilePath, root)) {
        return false;
    }
    const Json::Value& traffic = root[JSON_TRAFFIC];
    if (!traffic.isArray()) {
        return false;
    }
    int index = FindTrafficIndex(traffic, domain);
    if (index < 0) {
        return false;
    }
    const Json::Value& record = traffic[static_cast<Json::ArrayIndex>(index)];
    used.domain = domain;
    used.dailyUsed = record[FIELD_DAILY_USED_TRAFFIC].asInt64();
    used.weeklyUsed = record[FIELD_WEEKLY_USED_TRAFFIC].asInt64();
    used.count = record[FIELD_COUNT].asInt();
    used.todayUsed = record[FIELD_TODAY_USED].asInt64();
    return true;
}

bool TrafficDbFile::UpdateUsedTraffic(const std::string& dbFilePath, const std::string& domain, int64_t dailySize,
    int64_t weeklySize, int count, int64_t todayUsed)
{
    std::lock_guard<std::mutex> lock(g_trafficDbFileMutex);
    Json::Value root;
    if (!Load(dbFilePath, root)) {
        return false;
    }
    Json::Value& traffic = root[JSON_TRAFFIC];
    if (!traffic.isArray()) {
        traffic = Json::Value(Json::arrayValue);
    }
    int index = FindTrafficIndex(traffic, domain);
    Json::Value record;
    if (index >= 0) {
        record = traffic[static_cast<Json::ArrayIndex>(index)];
    }
    record[FIELD_DOMAIN] = domain;
    record[FIELD_DAILY_USED_TRAFFIC] = dailySize;
    record[FIELD_WEEKLY_USED_TRAFFIC] = weeklySize;
    record[FIELD_COUNT] = count;
    record[FIELD_TODAY_USED] = todayUsed;
    if (index >= 0) {
        traffic[static_cast<Json::ArrayIndex>(index)] = record;
    } else {
        traffic.append(record);
    }
    return Save(dbFilePath, root);
}

void TrafficDbFile::RemoveDailyDomainRecords(const std::string& dbFilePath)
{
    std::lock_guard<std::mutex> lock(g_trafficDbFileMutex);
    Json::Value root;
    if (!Load(dbFilePath, root)) {
        return;
    }
    Json::Value& traffic = root[JSON_TRAFFIC];
    if (!traffic.isArray()) {
        return;
    }
    for (Json::ArrayIndex i = 0; i < traffic.size(); ++i) {
        traffic[i][FIELD_DAILY_USED_TRAFFIC] = 0;
        traffic[i][FIELD_COUNT] = 0;
        traffic[i][FIELD_TODAY_USED] = 0;
    }
    Save(dbFilePath, root);
}

void TrafficDbFile::RemoveWeeklyDomainRecords(const std::string& dbFilePath)
{
    std::lock_guard<std::mutex> lock(g_trafficDbFileMutex);
    Json::Value root;
    if (!Load(dbFilePath, root)) {
        return;
    }
    Json::Value& traffic = root[JSON_TRAFFIC];
    if (!traffic.isArray()) {
        return;
    }
    for (Json::ArrayIndex i = 0; i < traffic.size(); ++i) {
        traffic[i][FIELD_WEEKLY_USED_TRAFFIC] = 0;
    }
    Save(dbFilePath, root);
}

bool TrafficDbFile::GetDataEntries(const std::string& dbFilePath, std::vector<TrafficUsed>& entries)
{
    std::lock_guard<std::mutex> lock(g_trafficDbFileMutex);
    Json::Value root;
    if (!Load(dbFilePath, root)) {
        return false;
    }
    const Json::Value& traffic = root[JSON_TRAFFIC];
    if (!traffic.isArray()) {
        return false;
    }
    for (Json::ArrayIndex i = 0; i < traffic.size(); ++i) {
        const Json::Value& record = traffic[i];
        if (record[FIELD_COUNT].asInt() == 0) {
            continue;
        }
        TrafficUsed used;
        used.domain = record[FIELD_DOMAIN].asString();
        used.dailyUsed = record[FIELD_DAILY_USED_TRAFFIC].asInt64();
        used.weeklyUsed = record[FIELD_WEEKLY_USED_TRAFFIC].asInt64();
        used.todayUsed = record[FIELD_TODAY_USED].asInt64();
        used.count = record[FIELD_COUNT].asInt();
        entries.emplace_back(used);
    }
    return true;
}
} // HiviewDFX
} // OHOS
