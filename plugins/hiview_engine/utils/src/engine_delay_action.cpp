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
    std::lock_guard<ffrt::mutex> lockGuard(mutex_);
    if (ffrtQueue_ == nullptr) {
        ffrtQueue_ = std::make_unique<ffrt::queue>("eng-util-delayqueue");
    }
    if (delayTaskValid_) {
        ffrtQueue_->cancel(delayTaskHandle_);
        delayTaskValid_ = false;
    }
    delayTaskHandle_ = ffrtQueue_->submit_h([this]() {
        this->TimeOut();
    }, ffrt::task_attr().name("eng-util-delay").delay(delayActionInterval * SECOND_TO_US));
    delayTaskValid_ = true;
}
} // OHOS::HiviewDFX
