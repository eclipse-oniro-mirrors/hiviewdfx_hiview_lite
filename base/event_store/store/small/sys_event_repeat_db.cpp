/*
 * Copyright (c) 2024-2026 Huawei Device Co., Ltd.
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

// 裁剪说明（design 4.6.1）：standard的sys_event_repeat_db.cpp使用relational_store的
// NativeRdb持久化事件去重历史记录（sys_event_history表），small设备裁剪native_rdb部件。
// 本文件为small适配实现：改用JSON文件存储（sys_event_history.json），语义与standard
// 一致（Insert/Update/QueryHappentime/Clear/CheckAndClearDb），存储目录复用
// SysEventDatabase::GetDatabaseDir()。头文件sys_event_repeat_db.h与standard共用。

#include "sys_event_repeat_db.h"

#include <fstream>

#include "file_util.h"
#include "hiview_logger.h"
#include "json/json.h"
#include "sys_event_database.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("HiView-SysEvent-Repeat-Db");
namespace {
inline constexpr char DB_FILE_NAME[] = "sys_event_history.json";
constexpr int32_t MAX_DB_COUNT = 10000;

inline constexpr char COLUMN_DOMAIN[] = "domain";
inline constexpr char COLUMN_NAME[] = "name";
inline constexpr char COLUMN_EVENT_HASH[] = "eventHash";
inline constexpr char COLUMN_HAPPENTIME[] = "happentime";

std::string GetDbFilePath()
{
    return EventStore::SysEventDatabase::GetInstance().GetDatabaseDir() + DB_FILE_NAME;
}

bool LoadRecords(Json::Value& records)
{
    std::ifstream fin(GetDbFilePath(), std::ifstream::binary);
    if (!fin.is_open()) {
        return false;
    }
    Json::CharReaderBuilder jsonRBuilder;
    JSONCPP_STRING errs;
    if (!parseFromStream(jsonRBuilder, fin, &records, &errs)) {
        HIVIEW_LOGE("failed to parse repeat history json, err=%{public}s", errs.c_str());
        return false;
    }
    return records.isArray();
}

bool SaveRecords(const Json::Value& records)
{
    Json::StreamWriterBuilder builder;
    builder.settings_["indentation"] = "";
    std::string content = Json::writeString(builder, records);
    if (!FileUtil::SaveStringToFile(GetDbFilePath(), content)) {
        HIVIEW_LOGE("failed to save repeat history json.");
        return false;
    }
    return true;
}
}

SysEventRepeatDb::SysEventRepeatDb()
{
    // 文件存储无需初始化数据库连接，记录数惰性统计
}

bool SysEventRepeatDb::Insert(const SysEventHashRecord &sysEventHashRecord)
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    Json::Value records;
    LoadRecords(records);
    if (!records.isArray()) {
        records = Json::Value(Json::arrayValue);
    }
    Json::Value record;
    record[COLUMN_DOMAIN] = sysEventHashRecord.domain;
    record[COLUMN_NAME] = sysEventHashRecord.name;
    record[COLUMN_EVENT_HASH] = sysEventHashRecord.eventHash;
    record[COLUMN_HAPPENTIME] = sysEventHashRecord.happentime;
    records.append(record);
    ++dbCount_;
    return SaveRecords(records);
}

bool SysEventRepeatDb::Update(const SysEventHashRecord &sysEventHashRecord)
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    Json::Value records;
    if (!LoadRecords(records)) {
        return false;
    }
    for (auto& record : records) {
        if (record[COLUMN_DOMAIN].asString() != sysEventHashRecord.domain ||
            record[COLUMN_NAME].asString() != sysEventHashRecord.name ||
            record[COLUMN_EVENT_HASH].asString() != sysEventHashRecord.eventHash) {
            continue;
        }
        record[COLUMN_HAPPENTIME] = sysEventHashRecord.happentime;
        return SaveRecords(records);
    }
    return false;
}

int64_t SysEventRepeatDb::QueryHappentime(SysEventHashRecord &sysEventHashRecord)
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    Json::Value records;
    if (!LoadRecords(records)) {
        return 0;
    }
    for (const auto& record : records) {
        if (record[COLUMN_DOMAIN].asString() != sysEventHashRecord.domain ||
            record[COLUMN_NAME].asString() != sysEventHashRecord.name ||
            record[COLUMN_EVENT_HASH].asString() != sysEventHashRecord.eventHash) {
            continue;
        }
        return record[COLUMN_HAPPENTIME].asInt64();
    }
    return 0;
}

void SysEventRepeatDb::ClearHistory(const int64_t happentime)
{
    Json::Value records;
    if (!LoadRecords(records)) {
        return;
    }
    Json::Value kept(Json::arrayValue);
    for (const auto& record : records) {
        if (record[COLUMN_HAPPENTIME].asInt64() < happentime) {
            continue;
        }
        kept.append(record);
    }
    if (static_cast<int64_t>(kept.size()) < static_cast<int64_t>(records.size())) {
        SaveRecords(kept);
    }
}

void SysEventRepeatDb::CheckAndClearDb(const int64_t happentime)
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    if (dbCount_ <= MAX_DB_COUNT) {
        return;
    }
    ClearHistory(happentime);
    RefreshDbCount();
}

void SysEventRepeatDb::Clear(const int64_t happentime)
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    ClearHistory(happentime);
    RefreshDbCount();
}

void SysEventRepeatDb::RefreshDbCount()
{
    Json::Value records;
    if (!LoadRecords(records)) {
        dbCount_ = 0;
        return;
    }
    dbCount_ = static_cast<int64_t>(records.size());
}

void SysEventRepeatDb::Release()
{
    // 文件存储无数据库连接，无需释放；保留接口以兼容standard头
}

} // HiviewDFX
} // OHOS
