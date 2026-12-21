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
#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "event.h"
#include "event_loop.h"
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

private:
    std::atomic<bool> hasLoaded_ {false};
    std::shared_ptr<EventLoop> workerLoop_;
};
} // namespace HiviewDFX
} // namespace OHOS
#endif // FAULT_LOG_PACK_PLUGIN_H
