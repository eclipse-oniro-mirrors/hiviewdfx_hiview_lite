/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: hiview engine delay action
 * Create: 2025-08-30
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

#ifndef HIVIEW_ENGINE_DELAY_ACTION_H
#define HIVIEW_ENGINE_DELAY_ACTION_H

#include <mutex>

#include "ffrt.h"

namespace OHOS::HiviewDFX {
class EngineDelayAction {
protected:
    virtual void ExecuteDelayAction() = 0;
    void StartDelayActionTimer(uint64_t delayActionInterval);

private:
    void TimeOut();

private:
    ffrt::task_handle delayTaskHandle_;
    bool delayTaskValid_ = false;
    std::unique_ptr<ffrt::queue> ffrtQueue_;
    ffrt::mutex mutex_;
};
} // OHOS::HiviewDFX
#endif // HIVIEW_ENGINE_DELAY_ACTION_H
