/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: fault log pack plugin implementation (small device trimmed version)
 * Create: 2026-10-22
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

#include "fault_log_pack_plugin.h"

#include <cinttypes>

#include "common_utils.h"
#include "engine_utils.h"
#include "fault_log_pack_common_define.h"
#include "fault_log_pack_database_helper.h"
#include "file_util.h"
#include "hiview_logger.h"
#include "log_constants.h"
#include "log_file_manager.h"
#include "plugin_factory.h"
#include "string_util.h"
#include "sys_event_dao.h"
#include "threshold_guard.h"
#include "time_util.h"
#include "zip_util.h"

namespace OHOS {
namespace HiviewDFX {
REGISTER(FaultLogPackPlugin);
DEFINE_LOG_TAG("FaultLogPackPlugin");
namespace {
constexpr const int LOG_LOW_BIT_NUM = 5;

void ConvertEventJson(const std::string& jsonInfo, std::unordered_map<std::string, std::string>& paramMap)
{
    if (jsonInfo.empty()) {
        HIVIEW_LOGI("json info is empty.");
        return;
    }
    cJSON* jsonRoot = cJSON_Parse(jsonInfo.c_str());
    if (jsonRoot == nullptr) {
        HIVIEW_LOGE("parse json error.");
        return;
    }

    cJSON *item = nullptr;
    cJSON_ArrayForEach(item, jsonRoot) {
        if (item == nullptr || item->string == nullptr) {
            HIVIEW_LOGW("json key error.");
            continue;
        }
        std::string key = std::string(item->string);
        if (cJSON_IsNumber(item)) {
            paramMap.insert({key, std::to_string(static_cast<int64_t>(cJSON_GetNumberValue(item)))});
        }

        if (cJSON_IsString(item) && item->valuestring != nullptr) {
            paramMap.insert({key, std::string(item->valuestring)});
        }
    }
    cJSON_Delete(jsonRoot);
}

void PackFaultLogs(FaultLogPack::FaultLogPackData& packData,
    const std::list<LogPackUnit>& logPackList, LogFileManager& manager)
{
    HIVIEW_LOGI("start, id: %{public}s, time: %{public}" PRId64 ", %{public}s-%{public}s",
                packData.eventId.c_str(), packData.startTime, packData.domain.c_str(), packData.name.c_str());
    if (ThresholdGuard::GetInstance().CheckTrafficOverflow(packData)) {
        HIVIEW_LOGI("traffic overflow, %{public}s-%{public}s", packData.domain.c_str(), packData.name.c_str());
        packData.reason = FaultLogPack::TRAFFIC_OVER_FLOW;
        return;
    }
    std::string tempPath = ThresholdGuard::GetInstance().GenerateFaultZipFileName(
        packData.domain, packData.name, packData.eventId, CommonUtils::GetTransformedUid(packData.uid));
    if (tempPath.empty()) {
        manager.DeleteFiles(logPackList);
        HIVIEW_LOGW("invalid zip path, %{public}s-%{public}s", packData.domain.c_str(), packData.name.c_str());
        packData.reason = FaultLogPack::INVALID_ZIP_PATH;
        return;
    }
    zipFile zipFile = ZipUtil::CreateZipFile(tempPath.c_str());
    if (zipFile == nullptr) {
        manager.DeleteFiles(logPackList);
        HIVIEW_LOGW("generate zip file failed, %{public}s-%{public}s", packData.domain.c_str(), packData.name.c_str());
        packData.reason = FaultLogPack::ZIP_CREATE_FAILED;
        return;
    }
    std::vector<std::string> droppedFilesInfo;
    for (auto ite = logPackList.cbegin(); ite != logPackList.cend(); ++ite) {
        int errcode = ZipUtil::AddFileInZip(zipFile, ite->logSrcPath_, KEEP_ONE_PARENT_PATH, ite->logDestPath_);
        if (errcode != 0) {
            droppedFilesInfo.emplace_back("FilePath: " + ite->logSrcPath_ + "; Reason: " + std::to_string(errcode));
        }
    }
    manager.RecordMaintainInfo("dropped files :", droppedFilesInfo);
    packData.endTime = TimeUtil::GetMilliseconds();
    HIVIEW_LOGI("end, time:  %{public}" PRId64 ", %{public}s-%{public}s",
        packData.endTime, packData.domain.c_str(), packData.name.c_str());
    auto costTime = packData.endTime > packData.startTime ? packData.endTime - packData.startTime : 0;
    manager.RecordMaintainInfo("cost time (ms) :", {std::to_string(costTime)});
    ZipUtil::AddFileInZip(zipFile, manager.GetMaintainFilePath(), KEEP_ONE_PARENT_PATH);
    ZipUtil::CloseZipFile(zipFile);
    ThresholdGuard::GetInstance().CheckAfterPacking(packData, tempPath);
    manager.DeleteFiles(logPackList);
    FileUtil::RemoveFile(tempPath);
}

void RenameLogWithTmpSuffix(const std::vector<std::string>& files)
{
    for (auto& file : files) {
        if (file.find(".tmp") == std::string::npos) {
            continue;
        }
        std::string newFile = StringUtil::ReplaceStr(file, ".tmp", "_interrupt.zip");
        if (!FileUtil::RenameFile(file, newFile)) {
            HIVIEW_LOGW("rename failed");
        }
    }
}

void RenameTempCaptureLog()
{
    std::vector<std::string> remoteLogFiles;
    // 裁剪说明：闭源同时处理betaclub日志目录（BETACLUB_LOG_DIR），betaclub功能不在本次开源范围，仅处理remotelog。
    FileUtil::GetDirFiles(FilePathConstants::REMOTE_LOG_DIR, remoteLogFiles);
    RenameLogWithTmpSuffix(remoteLogFiles);
}
}

FaultLogPackPlugin::FaultLogPackPlugin()
{
}

FaultLogPackPlugin::~FaultLogPackPlugin()
{
}

void FaultLogPackPlugin::OnLoad()
{
    HIVIEW_LOGI("load fault log pack plugin");
    ThresholdGuard::GetInstance().Init();
    FileUtil::ForceRemoveDirectory(EngineUtils::GetLogPackTempDir(), false);
    RenameTempCaptureLog();
    {
        std::lock_guard<std::mutex> lock(queueMtx_);
        queueStopped_ = false;
        worker_ = std::thread([this] { WorkerLoop(); });
    }
    auto context = GetHiviewContext();
    if (context != nullptr) {
        context->RegisterUnorderedEventListener(std::static_pointer_cast<FaultLogPackPlugin>(shared_from_this()));
    }
    hasLoaded_ = true;
}

void FaultLogPackPlugin::OnUnload()
{
    HIVIEW_LOGI("unload fault log pack plugin");
    hasLoaded_ = false;
    std::thread workerToJoin;
    {
        std::lock_guard<std::mutex> lock(queueMtx_);
        if (!queueStopped_) {
            // 排水语义：worker将剩余任务执行完毕后退出（与原串行队列Stop行为一致）
            queueStopped_ = true;
            queueCv_.notify_all();
            workerToJoin = std::move(worker_);
        }
    }
    if (workerToJoin.joinable()) {
        workerToJoin.join();
    }
}

void FaultLogPackPlugin::WorkerLoop()
{
    std::function<void()> task;
    while (true) {
        {
            std::unique_lock<std::mutex> lock(queueMtx_);
            queueCv_.wait(lock, [this] { return queueStopped_ || !queueTasks_.empty(); });
            if (queueTasks_.empty()) {
                return;
            }
            task = std::move(queueTasks_.front());
            queueTasks_.pop_front();
        }
        task();
    }
}

void FaultLogPackPlugin::OnEventListeningCallback(const Event& event)
{
    if (!hasLoaded_) {
        HIVIEW_LOGE("fault log pack plugin not ready");
        return;
    }
    if (event.messageType_ != Event::MessageType::SYS_EVENT) {
        HIVIEW_LOGE("receive out of sys event type");
        return;
    }
    Event& eventRef = const_cast<Event&>(event);
    SysEvent& sysEvent = static_cast<SysEvent&>(eventRef);
    PackAndRecordFaultLogs(sysEvent);
}

void FaultLogPackPlugin::OnUnorderedEvent(const Event& msg)
{
    (void)msg;
}

std::string FaultLogPackPlugin::GetListenerName()
{
    return "fault_log_pack";
}

void FaultLogPackPlugin::Dump(int fd, const std::vector<std::string>& cmds)
{
    (void)fd;
    (void)cmds;
}

void FaultLogPackPlugin::PackAndRecordFaultLogs(SysEvent& sysEvent)
{
    std::shared_ptr<LogFileManager> manager = std::make_shared<LogFileManager>(true);
    std::list<LogItemPtr> logItems;
    manager->GetLogItems(LOG_BUSINESS_TYPE_FAULT, sysEvent.domain_, sysEvent.eventName_, logItems);
    if (logItems.empty()) {
        HIVIEW_LOGD("no log configed, %{public}s-%{public}s", sysEvent.domain_.c_str(), sysEvent.eventName_.c_str());
        return;
    }
    auto faultLogPackData = std::make_shared<FaultLogPack::FaultLogPackData>(sysEvent.domain_, sysEvent.eventName_);
    if (ThresholdGuard::GetInstance().CheckTrafficOverflow(*faultLogPackData)) {
        sysEvent.SetLog(LOG_NOT_ALLOW_PACK | LOG_THRESHOLD);
        return;
    }
    EventStore::SysEventDao::CheckRepeat(sysEvent);
    if ((sysEvent.log_ >> LOG_LOW_BIT_NUM) != 0) { // 0 is allow pack log
        return;
    }
    std::unordered_map<std::string, std::string> paramMap;
    ConvertEventJson(sysEvent.AsJsonStr(), paramMap);
    faultLogPackData->eventId = (paramMap.find("id_") != paramMap.end()) ? paramMap["id_"] : "";
    faultLogPackData->uid = sysEvent.GetUid();
    faultLogPackData->startTime = TimeUtil::GetMilliseconds();
    {
        std::lock_guard<std::mutex> lock(queueMtx_);
        queueTasks_.push_back([faultLogPackData, logItems, paramMap, manager] {
            FaultLogPackDatabaseHelper::GetInstance().Replace(*faultLogPackData); // record start time
            std::list<LogPackUnit> logPackList;
            manager->GetFaultLogListFromItems(logItems, paramMap, logPackList);
            PackFaultLogs(*faultLogPackData, logPackList, *manager);
            FaultLogPackDatabaseHelper::GetInstance().Replace(*faultLogPackData);
        });
    }
    queueCv_.notify_one();
}
} // namespace HiviewDFX
} // namespace OHOS
