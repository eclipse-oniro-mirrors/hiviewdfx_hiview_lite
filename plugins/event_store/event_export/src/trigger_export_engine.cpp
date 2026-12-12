/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include "trigger_export_engine.h"

#include <chrono>
#include <thread>

#include "export_dir_creator.h"
#include "event_export_util.h"
#include "hiview_logger.h"
#include "setting_observer_manager.h"
#include "time_util.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("HiView-TriggerExportFlow");
namespace {
constexpr int FIRST_TASK_ID = 1;

int64_t CalculateTimeDuration(int64_t ts1, int64_t ts2)
{
    return (ts1 > ts2) ? (ts1 - ts2) : (ts2 - ts1);
}
}

TriggerExportEngine& TriggerExportEngine::GetInstance()
{
    static TriggerExportEngine instance;
    return instance;
}

void TriggerExportEngine::ProcessEvent(std::shared_ptr<SysEvent> sysEvent)
{
    {
        std::unique_lock<std::mutex> lock(delayMutex_);
        if (sysEvent == nullptr || isTaskNeedDelay_) {
            return;
        }
    }
    std::vector<std::shared_ptr<ExportConfig>> configs;
    GetReportIntervalMatchedConfigs(configs, sysEvent->GetReportInterval());
    if (configs.empty()) {
        return;
    }
    std::thread([this, sysEvent, configs] () {
        std::unique_lock<std::mutex> lock(taskMapMutex_);
        for (auto& config : configs) {
            auto iter = taskMap_.find(config->moduleName);
            if (iter == taskMap_.end()) {
                BuildNewTaskList(sysEvent, config);
            } else {
                RebuildExistTaskList(iter->second, sysEvent, config);
            }
        }
    }).detach();
}

void TriggerExportEngine::SetTaskDelayedSecond(int second)
{
    taskDelaySecond_ = second;
}

TriggerExportEngine::TriggerExportEngine()
{
    ExportConfigManager::GetInstance().GetTriggerExportConfigs(exportConfigs_);
    HIVIEW_LOGI("total count of trigger config is %{public}zu", exportConfigs_.size());
    if (exportConfigs_.empty()) {
        return;
    }

    for (const auto& config : exportConfigs_) {
        // in order to avoid visit permission,
        // the export directories must be created before any export task start
        (void)ExportDirCreator::GetInstance().CreateExportDir(config->exportDir);
    }

    std::thread([this] () {
            InitTaskQueue();
            InitByAllExportConfigs();
        }).detach();

    // delay 3 mins to export
    std::thread([this] () {
            std::this_thread::sleep_for(std::chrono::seconds(taskDelaySecond_));
            CancelExportDelay();
        }).detach();
}

TriggerExportEngine::~TriggerExportEngine()
{
    for (auto& config : exportConfigs_) {
        EventExportUtil::UnregisterSettingObserver(config);
    }

    std::thread workerToJoin;
    {
        std::lock_guard<std::mutex> lock(taskQueueMtx_);
        if (!taskQueueStopped_) {
            // 排水语义：worker将剩余任务执行完毕后退出（与原队列destroy行为一致）
            taskQueueStopped_ = true;
            taskQueueCv_.notify_all();
            workerToJoin = std::move(taskQueueWorker_);
        }
    }
    if (workerToJoin.joinable()) {
        workerToJoin.join();
    }
}

void TriggerExportEngine::RebuildExistTaskList(TriggerTaskList& taskList, std::shared_ptr<SysEvent> event,
    std::shared_ptr<ExportConfig> config)
{
    std::shared_ptr<TriggerExportTask> lastTask = nullptr;
    if (!taskList.empty()) {
        lastTask = taskList.back();
    }
    if ((lastTask == nullptr) || (CalculateTimeDuration(lastTask->GetTimeStamp(), event->happenTime_) >
        config->taskTriggerCycle * TimeUtil::SEC_TO_MILLISEC)) {
        int newTaskId = (lastTask == nullptr) ? FIRST_TASK_ID : lastTask->GetId() + 1;
        auto newTask = std::make_shared<TriggerExportTask>(config, newTaskId);
        newTask->AppendEvent(event);
        taskList.emplace_back(newTask);
        StartTask(newTask, true);
    } else {
        lastTask->AppendEvent(event);
    }
}

void TriggerExportEngine::BuildNewTaskList(std::shared_ptr<SysEvent> event, std::shared_ptr<ExportConfig> config)
{
    std::list<std::shared_ptr<TriggerExportTask>> taskList;
    auto newTask = std::make_shared<TriggerExportTask>(config, FIRST_TASK_ID);
    newTask->AppendEvent(event);
    taskList.emplace_back(newTask);
    taskMap_.insert(std::make_pair(config->moduleName, taskList));
    StartTask(newTask, true);
}

void TriggerExportEngine::CancelExportDelay()
{
    HIVIEW_LOGI("cancel trigger export delay");
    {
        std::unique_lock<std::mutex> lock(delayMutex_);
        isTaskNeedDelay_ = false;
    }
    std::unique_lock<std::mutex> lock(taskMapMutex_);
    for (auto& taskItem : taskMap_) {
        auto& allTaskInSameModule = taskItem.second;
        if (allTaskInSameModule.empty()) {
            continue;
        }
        for (auto& task : allTaskInSameModule) {
            StartTask(task, false);
        }
    }
}

void TriggerExportEngine::StartTask(std::shared_ptr<TriggerExportTask> task, bool isDelayed)
{
    {
        std::unique_lock<std::mutex> lock(delayMutex_);
        if (isTaskNeedDelay_ || taskQueueStopped_) {
            return;
        }
    }
    std::function<void()> taskFunc = [this, task, isDelayed] () {
        if (task == nullptr) {
            return;
        }
        if (isDelayed) {
            std::this_thread::sleep_for(task->GetTriggerCycle());
        }
        task->Run();

        // remove task cache from list
        RemoveTask(task);
    };
    {
        std::lock_guard<std::mutex> lock(taskQueueMtx_);
        taskQueue_.push_back(std::move(taskFunc));
    }
    taskQueueCv_.notify_one();
}

void TriggerExportEngine::RemoveTask(std::shared_ptr<TriggerExportTask> task)
{
    std::unique_lock<std::mutex> lock(taskMapMutex_);
    auto mapIter = taskMap_.find(task->GetModuleName());
    if (mapIter == taskMap_.end()) {
        return;
    }
    auto& taskList = mapIter->second;
    for (auto iter = taskList.begin(); iter != taskList.end(); ++iter) {
        if ((*iter)->GetId() == task->GetId()) {
            taskList.erase(iter);
            break;
        }
    }
}

void TriggerExportEngine::InitByAllExportConfigs()
{
    std::unique_lock<std::mutex> lock(taskMapMutex_);
    for (auto& config : exportConfigs_) {
        // register setting observer
        if (!EventExportUtil::RegisterSettingObserver(config)) {
            continue;
        }
        EventExportUtil::SyncDbByExportSwitchStatus(config,
            SettingObserverManager::GetInstance()->GetStringValue(config->exportSwitchParam.name)
            != config->exportSwitchParam.enabledVal);
        // init task by config
        auto mapIter = taskMap_.find(config->moduleName);
        if (mapIter == taskMap_.end()) {
            std::list<std::shared_ptr<TriggerExportTask>> taskList;
            auto task = std::make_shared<TriggerExportTask>(config, FIRST_TASK_ID);
            taskList.emplace_back(task);
            taskMap_.insert(std::make_pair(config->moduleName, taskList));
        }
    }
}

void TriggerExportEngine::InitTaskQueue()
{
    // init serial task queue
    std::lock_guard<std::mutex> lock(taskQueueMtx_);
    if (!taskQueueWorker_.joinable()) {
        taskQueueWorker_ = std::thread([this] { TaskQueueWorker(); });
    }
}

void TriggerExportEngine::TaskQueueWorker()
{
    std::function<void()> taskFunc;
    while (true) {
        {
            std::unique_lock<std::mutex> lock(taskQueueMtx_);
            taskQueueCv_.wait(lock, [this] { return taskQueueStopped_ || !taskQueue_.empty(); });
            if (taskQueue_.empty()) {
                return;
            }
            taskFunc = std::move(taskQueue_.front());
            taskQueue_.pop_front();
        }
        taskFunc();
    }
}

void TriggerExportEngine::GetReportIntervalMatchedConfigs(std::vector<std::shared_ptr<ExportConfig>>& configs,
    int16_t eventReportInterval)
{
    for (auto& config : exportConfigs_) {
        if (config->taskType != eventReportInterval) {
            continue;
        }
        configs.emplace_back(config);
    }
}
} // namespace HiviewDFX
} // namespace OHOS