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

// 裁剪说明（design 4.6.1）：standard的export_db_storage.cpp使用restorable_db_store
// （NativeRdb）持久化事件导出模块状态（module_export_details表），small设备裁剪
// native_rdb部件。本文件为small适配实现：改用JSON文件存储（event_export_mgr.json），
// 语义与standard一致（Insert/UpdateExportEnabledSeq/UpdateExportedMaxSeq/Query），
// 存储目录复用export db store目录。头文件export_db_storage.h与standard共用。

#include "export_db_storage.h"

#include <fstream>
#include <mutex>

#include "file_util.h"
#include "hiview_logger.h"
#include "json/json.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("HiView-EventExportDb");
namespace {
inline constexpr char DB_FILE_NAME[] = "event_export_mgr.json";
constexpr char COLUMN_MODULE_NAME[] = "module_name";
constexpr char COLUMN_EXPORT_ENABLED_SEQ[] = "export_enabled_seq";
constexpr char COLUMN_EXPORTED_MAX_SEQ[] = "exported_max_seq";

std::mutex g_dbFileMutex;

std::string GetDbFilePath(const std::string& dbStoreDir)
{
    return FileUtil::IncludeTrailingPathDelimiter(dbStoreDir) + DB_FILE_NAME;
}

bool LoadRecords(const std::string& dbStoreDir, Json::Value& records)
{
    std::ifstream fin(GetDbFilePath(dbStoreDir), std::ifstream::binary);
    if (!fin.is_open()) {
        return false;
    }
    Json::CharReaderBuilder jsonRBuilder;
    JSONCPP_STRING errs;
    if (!parseFromStream(jsonRBuilder, fin, &records, &errs)) {
        HIVIEW_LOGE("failed to parse export detail json, err=%{public}s", errs.c_str());
        return false;
    }
    return records.isArray();
}

bool SaveRecords(const std::string& dbStoreDir, const Json::Value& records)
{
    Json::StreamWriterBuilder builder;
    builder.settings_["indentation"] = "";
    std::string content = Json::writeString(builder, records);
    if (!FileUtil::SaveStringToFile(GetDbFilePath(dbStoreDir), content)) {
        HIVIEW_LOGE("failed to save export detail json.");
        return false;
    }
    return true;
}

int FindRecordIndex(const Json::Value& records, const std::string& moduleName)
{
    for (Json::ArrayIndex i = 0; i < records.size(); ++i) {
        if (records[i][COLUMN_MODULE_NAME].asString() == moduleName) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void ConvertToRecord(const Json::Value& record, ExportDetailRecord& outRecord)
{
    outRecord.moduleName = record[COLUMN_MODULE_NAME].asString();
    outRecord.exportEnabledSeq = record[COLUMN_EXPORT_ENABLED_SEQ].asInt64();
    outRecord.exportedMaxSeq = record[COLUMN_EXPORTED_MAX_SEQ].asInt64();
}

Json::Value ConvertToJson(const ExportDetailRecord& record)
{
    Json::Value jsonRecord;
    jsonRecord[COLUMN_MODULE_NAME] = record.moduleName;
    jsonRecord[COLUMN_EXPORT_ENABLED_SEQ] = record.exportEnabledSeq;
    jsonRecord[COLUMN_EXPORTED_MAX_SEQ] = record.exportedMaxSeq;
    return jsonRecord;
}
}

ExportDbStorage::ExportDbStorage(const std::string& dbStoreDir)
{
    // 文件存储无需初始化数据库连接，目录由调用方保证存在
    dbStoreDir_ = dbStoreDir;
}

void ExportDbStorage::InsertExportDetailRecord(ExportDetailRecord& record)
{
    std::lock_guard<std::mutex> lock(g_dbFileMutex);
    Json::Value records;
    LoadRecords(dbStoreDir_, records);
    if (!records.isArray()) {
        records = Json::Value(Json::arrayValue);
    }
    if (FindRecordIndex(records, record.moduleName) >= 0) {
        HIVIEW_LOGW("record already exists, module=%{public}s", record.moduleName.c_str());
        return;
    }
    records.append(ConvertToJson(record));
    SaveRecords(dbStoreDir_, records);
}

void ExportDbStorage::UpdateExportEnabledSeq(ExportDetailRecord& record)
{
    UpdateExportDetailRecordSeq(record, COLUMN_EXPORT_ENABLED_SEQ, record.exportEnabledSeq);
}

void ExportDbStorage::UpdateExportedMaxSeq(ExportDetailRecord& record)
{
    UpdateExportDetailRecordSeq(record, COLUMN_EXPORTED_MAX_SEQ, record.exportedMaxSeq);
}

void ExportDbStorage::QueryExportDetailRecord(const std::string& moduleName, ExportDetailRecord& record)
{
    std::lock_guard<std::mutex> lock(g_dbFileMutex);
    if (moduleName.empty()) {
        HIVIEW_LOGW("query record with an empty module name");
        return;
    }
    Json::Value records;
    if (!LoadRecords(dbStoreDir_, records)) {
        return;
    }
    int index = FindRecordIndex(records, moduleName);
    if (index < 0) {
        HIVIEW_LOGW("no record with name %{public}s found", moduleName.c_str());
        return;
    }
    ConvertToRecord(records[static_cast<Json::ArrayIndex>(index)], record);
}

void ExportDbStorage::InitDbStore(const std::string& dbStoreDir)
{
    // small文件存储无RDB初始化，见构造函数
    dbStoreDir_ = dbStoreDir;
}

void ExportDbStorage::UpdateExportDetailRecordSeq(ExportDetailRecord& record, const std::string& seqName,
    int64_t seqValue)
{
    std::lock_guard<std::mutex> lock(g_dbFileMutex);
    Json::Value records;
    if (!LoadRecords(dbStoreDir_, records)) {
        return;
    }
    int index = FindRecordIndex(records, record.moduleName);
    if (index < 0) {
        HIVIEW_LOGW("no record with name %{public}s found", record.moduleName.c_str());
        return;
    }
    records[static_cast<Json::ArrayIndex>(index)][seqName] = seqValue;
    SaveRecords(dbStoreDir_, records);
}
} // HiviewDFX
} // OHOS
