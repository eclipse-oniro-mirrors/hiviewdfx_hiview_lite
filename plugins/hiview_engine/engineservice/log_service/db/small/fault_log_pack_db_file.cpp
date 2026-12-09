/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: fault log pack database file storage (small adaptation)
 * Create: 2024-10-31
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

// 裁剪说明（开源迁移方案）：standard的fault_log_pack_database_helper.cpp使用NativeRdb的
// fault_log_pack_yyyymmdd.db（event_id唯一索引）持久化打包记录，small设备裁剪native_rdb部件。
// 本文件为small适配实现：改用JSON文件存储，语义与standard一致（按event_id upsert）。
// 文件名保持 .db 后缀并按天轮转，复用HiviewDbUtil的按天文件轮转/上传/老化逻辑。

#include "fault_log_pack_db_file.h"

#include <fstream>
#include <mutex>

#include "file_util.h"
#include "hiview_db_util.h"
#include "hiview_logger.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("FaultLogPackDbFile");
namespace {
constexpr char DB_FILE_NAME_PRE[] = "fault_log_pack_";
constexpr char JSON_RECORDS[] = "records";
constexpr char FIELD_DOMAIN[] = "domain";
constexpr char FIELD_NAME[] = "name";
constexpr char FIELD_EVENT_ID[] = "event_id";
constexpr char FIELD_START_TIME[] = "start_time";
constexpr char FIELD_END_TIME[] = "end_time";
constexpr char FIELD_FILE_NAME[] = "file_name";
constexpr char FIELD_FILE_SIZE[] = "file_size";
constexpr char FIELD_REASON[] = "reason";

std::mutex g_faultLogPackDbFileMutex;

int FindRecordIndex(const Json::Value& records, const std::string& eventId)
{
    for (Json::ArrayIndex i = 0; i < records.size(); ++i) {
        if (records[i][FIELD_EVENT_ID].asString() == eventId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

Json::Value ConvertToJson(const FaultLogPack::FaultLogPackData& info)
{
    Json::Value record;
    record[FIELD_DOMAIN] = info.domain;
    record[FIELD_NAME] = info.name;
    record[FIELD_EVENT_ID] = info.eventId;
    record[FIELD_START_TIME] = static_cast<Json::Int64>(info.startTime);
    record[FIELD_END_TIME] = static_cast<Json::Int64>(info.endTime);
    record[FIELD_FILE_NAME] = info.fileName;
    record[FIELD_FILE_SIZE] = static_cast<Json::Int64>(info.fileSize);
    record[FIELD_REASON] = info.reason;
    return record;
}
}

std::string FaultLogPackDbFile::Init(const std::string& dirPath)
{
    if (dirPath.empty()) {
        return "";
    }
    std::string dbPath = FileUtil::IncludeTrailingPathDelimiter(dirPath).append(
        HiviewDbUtil::CreateFileNameByDate(DB_FILE_NAME_PRE));
    std::lock_guard<std::mutex> lock(g_faultLogPackDbFileMutex);
    Json::Value root;
    if (Load(dbPath, root)) {
        return dbPath;
    }
    // Load 失败时 root 可能被解析污染为非 object 类型(如合法 JSON 数组),
    // jsoncpp 对非 object/非 null 值调用 operator[] 会抛 LogicError, 先重置
    root = Json::Value(Json::objectValue);
    root[JSON_RECORDS] = Json::Value(Json::arrayValue);
    if (!Save(dbPath, root)) {
        return "";
    }
    return dbPath;
}

bool FaultLogPackDbFile::Load(const std::string& dbFilePath, Json::Value& root)
{
    std::ifstream fin(dbFilePath, std::ifstream::binary);
    if (!fin.is_open()) {
        return false;
    }
    Json::CharReaderBuilder jsonRBuilder;
    JSONCPP_STRING errs;
    if (!parseFromStream(jsonRBuilder, fin, &root, &errs)) {
        HIVIEW_LOGE("failed to parse fault log pack json, err=%{public}s", errs.c_str());
        return false;
    }
    return root.isObject();
}

bool FaultLogPackDbFile::Save(const std::string& dbFilePath, const Json::Value& root)
{
    Json::StreamWriterBuilder builder;
    builder.settings_["indentation"] = "";
    std::string content = Json::writeString(builder, root);
    if (!FileUtil::SaveStringToFile(dbFilePath, content)) {
        HIVIEW_LOGE("failed to save fault log pack json, path=%{public}s", dbFilePath.c_str());
        return false;
    }
    return true;
}

void FaultLogPackDbFile::Replace(const std::string& dbFilePath,
    const FaultLogPack::FaultLogPackData& logPackData)
{
    if (dbFilePath.empty() || logPackData.eventId.empty()) {
        HIVIEW_LOGE("replace error, invalid db path or event id");
        return;
    }
    std::lock_guard<std::mutex> lock(g_faultLogPackDbFileMutex);
    Json::Value root;
    if (!Load(dbFilePath, root)) {
        // 同 Init: Load 失败时 root 可能被解析污染为非 object 类型, 先重置
        root = Json::Value(Json::objectValue);
    }
    Json::Value& records = root[JSON_RECORDS];
    if (!records.isArray()) {
        records = Json::Value(Json::arrayValue);
    }
    int index = FindRecordIndex(records, logPackData.eventId);
    Json::Value record = ConvertToJson(logPackData);
    if (index >= 0) {
        records[static_cast<Json::ArrayIndex>(index)] = record;
    } else {
        records.append(record);
    }
    if (!Save(dbFilePath, root)) {
        HIVIEW_LOGE("failed to save fault log pack json, path=%{public}s", dbFilePath.c_str());
    }
}
} // HiviewDFX
} // OHOS
