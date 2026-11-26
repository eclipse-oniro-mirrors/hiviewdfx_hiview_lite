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

// 裁剪说明（design 4.6.1）：standard的daily_db_helper.cpp使用relational_store的
// NativeRdb持久化每日事件频次统计（events_count表），small设备裁剪native_rdb部件。
// 本文件为small适配实现：改用JSON文件存储，语义与standard一致
// （InsertEventInfo/UpdateEventInfo/QueryEventInfo/NeedReport/Report）。
// 文件名保持 .db 后缀（events_YYYYMMDD.db），复用HiviewDbUtil的按天文件轮转/
// 上传/老化逻辑（CreateFileNameByDate/GetDateFromDbFile/MoveDbFilesToUploadDir等），
// 仅文件内容由RDB表改为JSON数组。头文件daily_db_helper.h与standard共用。

#include "daily_db_helper.h"

#include <cmath>
#include <fstream>
#include <mutex>

#include "file_util.h"
#include "hisysevent_util.h"
#include "hiview_db_util.h"
#include "hiview_logger.h"
#include "json/json.h"
#include "time_util.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("DailyController");
namespace {
constexpr char EVENTS_COLUMN_DOMAIN[] = "domain";
constexpr char EVENTS_COLUMN_NAME[] = "name";
constexpr char EVENTS_COLUMN_COUNT[] = "count";
constexpr char EVENTS_COLUMN_EXCEED_TIME[] = "exceed_time";

std::mutex g_dbFileMutex;

bool LoadRecords(const std::string& dbPath, Json::Value& records)
{
    std::ifstream fin(dbPath, std::ifstream::binary);
    if (!fin.is_open()) {
        return false;
    }
    Json::CharReaderBuilder jsonRBuilder;
    JSONCPP_STRING errs;
    if (!parseFromStream(jsonRBuilder, fin, &records, &errs)) {
        HIVIEW_LOGE("failed to parse daily event json, err=%{public}s", errs.c_str());
        return false;
    }
    return records.isArray();
}

bool SaveRecords(const std::string& dbPath, const Json::Value& records)
{
    Json::StreamWriterBuilder builder;
    builder.settings_["indentation"] = "";
    std::string content = Json::writeString(builder, records);
    if (!FileUtil::SaveStringToFile(dbPath, content)) {
        HIVIEW_LOGE("failed to save daily event json, path=%{public}s", dbPath.c_str());
        return false;
    }
    return true;
}

int FindRecordIndex(const Json::Value& records, const std::string& domain, const std::string& name)
{
    for (Json::ArrayIndex i = 0; i < records.size(); ++i) {
        if (records[i][EVENTS_COLUMN_DOMAIN].asString() == domain &&
            records[i][EVENTS_COLUMN_NAME].asString() == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

Json::Value ConvertToJson(const DailyDbHelper::EventInfo& info)
{
    Json::Value record;
    record[EVENTS_COLUMN_DOMAIN] = info.domain;
    record[EVENTS_COLUMN_NAME] = info.name;
    record[EVENTS_COLUMN_COUNT] = info.count;
    record[EVENTS_COLUMN_EXCEED_TIME] = info.exceedTime;
    return record;
}

void ConvertToEventInfo(const Json::Value& record, DailyDbHelper::EventInfo& info)
{
    info.domain = record[EVENTS_COLUMN_DOMAIN].asString();
    info.name = record[EVENTS_COLUMN_NAME].asString();
    info.count = record[EVENTS_COLUMN_COUNT].asInt();
    info.exceedTime = record[EVENTS_COLUMN_EXCEED_TIME].asInt64();
}
}

DailyDbHelper::DailyDbHelper(const std::string& workPath) : workPath_(workPath), dbStore_(nullptr)
{
    InitDb();
}

void DailyDbHelper::InitDb()
{
    if (!InitDbPath()) {
        return;
    }
    InitDbStore();
}

bool DailyDbHelper::InitDbPath()
{
    if (workPath_.empty()) {
        HIVIEW_LOGW("db path is null");
        return false;
    }

    const std::string thresholdDir = "sys_event_threshold/";
    std::string tempDbPath = FileUtil::IncludeTrailingPathDelimiter(workPath_).append(thresholdDir);
    if (!FileUtil::IsDirectory(tempDbPath) && !FileUtil::ForceCreateDirectory(tempDbPath)) {
        HIVIEW_LOGE("failed to create dir=%{public}s", tempDbPath.c_str());
        return false;
    }
    tempDbPath.append(HiviewDbUtil::CreateFileNameByDate("events_"));
    dbPath_ = tempDbPath;
    HIVIEW_LOGI("succ to init db store path=%{public}s", dbPath_.c_str());
    return true;
}

void DailyDbHelper::InitDbStore()
{
    // 文件存储无需RDB初始化；若当天文件不存在则创建空JSON数组，
    // 保证后续Insert/Update/Query能正常读写
    Json::Value records;
    if (LoadRecords(dbPath_, records)) {
        return;
    }
    SaveRecords(dbPath_, Json::Value(Json::arrayValue));
}

int32_t DailyDbHelper::InsertEventInfo(const EventInfo& info)
{
    if (dbPath_.empty()) {
        return -1;
    }
    std::lock_guard<std::mutex> lock(g_dbFileMutex);
    Json::Value records;
    LoadRecords(dbPath_, records);
    if (!records.isArray()) {
        records = Json::Value(Json::arrayValue);
    }
    if (FindRecordIndex(records, info.domain, info.name) >= 0) {
        HIVIEW_LOGW("record already exists, domain=%{public}s, name=%{public}s",
            info.domain.c_str(), info.name.c_str());
        return -1;
    }
    records.append(ConvertToJson(info));
    if (!SaveRecords(dbPath_, records)) {
        return -1;
    }
    HIVIEW_LOGD("succ to insert event, domain=%{public}s, name=%{public}s",
        info.domain.c_str(), info.name.c_str());
    return 0;
}

int32_t DailyDbHelper::UpdateEventInfo(const EventInfo& info)
{
    if (dbPath_.empty()) {
        return -1;
    }
    std::lock_guard<std::mutex> lock(g_dbFileMutex);
    Json::Value records;
    if (!LoadRecords(dbPath_, records)) {
        return -1;
    }
    int index = FindRecordIndex(records, info.domain, info.name);
    if (index < 0) {
        HIVIEW_LOGW("no record found, domain=%{public}s, name=%{public}s",
            info.domain.c_str(), info.name.c_str());
        return -1;
    }
    Json::Value& record = records[static_cast<Json::ArrayIndex>(index)];
    record[EVENTS_COLUMN_COUNT] = info.count;
    if (info.exceedTime != 0) {
        record[EVENTS_COLUMN_EXCEED_TIME] = info.exceedTime;
    }
    if (!SaveRecords(dbPath_, records)) {
        return -1;
    }
    return 0;
}

int32_t DailyDbHelper::QueryEventInfo(EventInfo& info)
{
    if (dbPath_.empty()) {
        return -1;
    }
    std::lock_guard<std::mutex> lock(g_dbFileMutex);
    Json::Value records;
    if (!LoadRecords(dbPath_, records)) {
        return 0;
    }
    int index = FindRecordIndex(records, info.domain, info.name);
    if (index < 0) {
        // means that the event record is empty
        return 0;
    }
    ConvertToEventInfo(records[static_cast<Json::ArrayIndex>(index)], info);
    if (info.count < 0) {
        HIVIEW_LOGW("failed to get count value, domain=%{public}s, name=%{public}s",
            info.domain.c_str(), info.name.c_str());
        return -1;
    }
    HIVIEW_LOGD("succ to query event, domain=%{public}s, name=%{public}s, count=%{public}d",
        info.domain.c_str(), info.name.c_str(), info.count);
    return 0;
}

bool DailyDbHelper::NeedReport(int64_t nowTime)
{
    std::string dateOfDbFile = HiviewDbUtil::GetDateFromDbFile(dbPath_);
    std::string curDate = TimeUtil::TimestampFormatToDate(nowTime, "%Y%m%d");
    return dateOfDbFile != curDate;
}

void DailyDbHelper::Report()
{
    HIVIEW_LOGI("start to report event infos");
    PrepareOldDbFilesBeforeReport();
    ReportDailyEvent();
    PrepareNewDbFilesAfterReport();
}

void DailyDbHelper::PrepareOldDbFilesBeforeReport()
{
    // 1. Close the current db file
    CloseDbStore();

    // 2. Init upload directory
    if (!HiviewDbUtil::InitDbUploadPath(dbPath_, uploadPath_)) {
        return;
    }

    // 3. Move the db file to the upload directory
    HiviewDbUtil::MoveDbFilesToUploadDir(dbPath_, uploadPath_);

    // 4. Aging upload db files, only the latest 7 db files are retained
    HiviewDbUtil::TryToAgeUploadDbFiles(uploadPath_);
}

void DailyDbHelper::CloseDbStore()
{
    // 文件存储无数据库连接，仅清空路径状态以对齐standard语义
    std::lock_guard<std::mutex> lock(g_dbFileMutex);
    dbStore_ = nullptr;
}

void DailyDbHelper::ReportDailyEvent()
{
    std::string date = HiviewDbUtil::GetDateFromDbFile(dbPath_);
    HiSysEventParam params[] = {
        BUILD_PARAM("DATE", HISYSEVENT_STRING, s, PARAM_STR(date)),
    };
    int32_t ret = OH_HiSysEvent_Write(HiSysEvent::Domain::HIVIEWDFX, "EVENTS_DAILY", HISYSEVENT_FAULT,
        params, sizeof(params) / sizeof(HiSysEventParam));
    if (ret != 0) {
        HIVIEW_LOGW("failed to report event, ret=%{public}d", ret);
    }
}

void DailyDbHelper::PrepareNewDbFilesAfterReport()
{
    InitDb();
}
} // namespace HiviewDFX
} // namespace OHOS
