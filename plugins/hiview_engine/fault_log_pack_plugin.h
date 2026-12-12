/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: fault log pack plugin definition file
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

#ifndef FAULT_LOG_PACK_PLUGIN_H
#define FAULT_LOG_PACK_PLUGIN_H

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "event.h"
#include "log_item.h"
#include "plugin.h"
#include "sys_event.h"

namespace OHOS {
namespace HiviewDFX {
class FaultLogPackPlugin : public Plugin, public EventListener {
public:
    FaultLogPackPlugin();
    ~FaultLogPackPlugin() override;
    void OnLoad() override;
    void OnUnload() override;
    void OnEventListeningCallback(const Event& msg) override;
    void OnUnorderedEvent(const Event& msg) override;
    std::string GetListenerName() override;
    void Dump(int fd, const std::vector<std::string>& cmds) override;

private:
    void PackAndRecordFaultLogs(SysEvent& sysEvent);
    void WorkerLoop();

private:
    std::atomic<bool> hasLoaded_ {false};
    // 串行打包队列（替代原ffrt串行队列）：OnUnload时排水join
    std::mutex queueMtx_;
    std::condition_variable queueCv_;
    std::deque<std::function<void()>> queueTasks_;
    bool queueStopped_ = true;
    std::thread worker_;
};
} // namespace HiviewDFX
} // namespace OHOS
#endif // FAULT_LOG_PACK_PLUGIN_H
