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

#include <chrono>
#include <thread>

#include "hiview_logger.h"

namespace OHOS::HiviewDFX {
DEFINE_LOG_TAG("eng-util-delay");
namespace {
constexpr int SECOND_TO_US = 1000 * 1000;   // 10s
}

void EngineDelayAction::TimeOut()
{
    ExecuteDelayAction();
}

void EngineDelayAction::StartDelayActionTimer(uint64_t delayActionInterval)
{
    std::lock_guard<std::mutex> lockGuard(mutex_);
    if (delayTaskCancelFlag_ != nullptr) {
        // 取消旧的延迟任务（未到期则到期后不再执行）
        delayTaskCancelFlag_->store(true);
    }
    auto cancelFlag = std::make_shared<std::atomic<bool>>(false);
    delayTaskCancelFlag_ = cancelFlag;
    uint64_t delayUs = delayActionInterval * SECOND_TO_US;
    std::thread([this, cancelFlag, delayUs]() {
        std::this_thread::sleep_for(std::chrono::microseconds(delayUs));
        if (!cancelFlag->load()) {
            this->TimeOut();
        }
    }).detach();
}
} // OHOS::HiviewDFX
