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
constexpr int32_t MAX_DB_COUNT = 2000;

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
    std::ifstream fin(GetDbFilePath());
    if (!fin.is_open()) {
        return false;
    }
    records = Json::Value(Json::arrayValue);
    Json::CharReaderBuilder jsonRBuilder;
    JSONCPP_STRING errs;
    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty()) {
            continue;
        }
        Json::Value record;
        std::unique_ptr<Json::CharReader> reader(jsonRBuilder.newCharReader());
        if (!reader->parse(line.c_str(), line.c_str() + line.size(), &record, &errs)) {
            HIVIEW_LOGE("failed to parse repeat history line, err=%{public}s", errs.c_str());
            records = Json::Value(Json::arrayValue);
            return false;
        }
        records.append(record);
    }
    return true;
}

std::string SerializeRecord(const SysEventHashRecord& sysEventHashRecord)
{
    Json::Value record;
    record[COLUMN_DOMAIN] = sysEventHashRecord.domain;
    record[COLUMN_NAME] = sysEventHashRecord.name;
    record[COLUMN_EVENT_HASH] = sysEventHashRecord.eventHash;
    record[COLUMN_HAPPENTIME] = sysEventHashRecord.happentime;
    Json::StreamWriterBuilder builder;
    builder.settings_["indentation"] = "";
    return Json::writeString(builder, record);
}

bool SaveRecords(const Json::Value& records)
{
    Json::StreamWriterBuilder builder;
    builder.settings_["indentation"] = "";
    std::string content;
    for (const auto& record : records) {
        content.append(Json::writeString(builder, record)).append("\n");
    }
    if (content.empty()) {
        FileUtil::RemoveFile(GetDbFilePath());
        return true;
    }
    if (!FileUtil::SaveStringToFile(GetDbFilePath(), content)) {
        HIVIEW_LOGE("failed to save repeat history.");
        return false;
    }
    return true;
}

bool AppendRecord(const SysEventHashRecord& sysEventHashRecord)
{
    std::string dbFile = GetDbFilePath();
    std::string dbDir = dbFile.substr(0, dbFile.rfind("/"));
    if (!FileUtil::IsDirectory(dbDir) && !FileUtil::ForceCreateDirectory(dbDir)) {
        HIVIEW_LOGE("failed to create db dir %{public}s.", dbDir.c_str());
        return false;
    }
    std::ofstream fout(dbFile, std::ofstream::app);
    if (!fout.is_open()) {
        return false;
    }
    fout << SerializeRecord(sysEventHashRecord) << "\n";
    return fout.good();
}
}

SysEventRepeatDb::SysEventRepeatDb()
{
    std::ifstream fin(GetDbFilePath());
    if (!fin.is_open()) {
        return;
    }
    std::string line;
    while (std::getline(fin, line)) {
        if (!line.empty()) {
            ++dbCount_;
        }
    }
}

bool SysEventRepeatDb::Insert(const SysEventHashRecord &sysEventHashRecord)
{
    std::lock_guard<std::mutex> lock(dbMutex_);
    if (!AppendRecord(sysEventHashRecord)) {
        return false;
    }
    ++dbCount_;
    return true;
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
}

} // HiviewDFX
} // OHOS
