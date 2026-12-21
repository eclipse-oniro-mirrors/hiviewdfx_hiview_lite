/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: hiview engine database helper
 * Create: 2025-06-23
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

#include "engine_delay_action.h"

#include "event_loop.h"
#include "hiview_logger.h"

namespace OHOS::HiviewDFX {
DEFINE_LOG_TAG("eng-util-delay");

void EngineDelayAction::TimeOut()
{
    ExecuteDelayAction();
}

void EngineDelayAction::EnsureLoopStarted()
{
    if (delayLoop_ == nullptr) {
        delayLoop_ = std::make_shared<EventLoop>("engineDelayAction");
        delayLoop_->StartLoop();
    }
}

void EngineDelayAction::StartDelayActionTimer(uint64_t delayActionInterval)
{
    std::lock_guard<std::mutex> lockGuard(mutex_);
    EnsureLoopStarted();
    if (delayTaskSeq_ != 0) {
        delayLoop_->RemoveEvent(delayTaskSeq_);
        delayTaskSeq_ = 0;
    }
    delayTaskSeq_ = delayLoop_->AddTimerEvent(nullptr, nullptr,
        [this] { TimeOut(); }, delayActionInterval, false);
}
} // OHOS::HiviewDFX
