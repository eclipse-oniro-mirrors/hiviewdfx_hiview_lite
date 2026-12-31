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

#include "privacy_controller.h"

#include "hiview_logger.h"
#include "plugin_factory.h"
#include "privacy_manager.h"
#include "string_util.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
REGISTER(PrivacyController);
DEFINE_LOG_TAG("PrivacyController");
}

void PrivacyController::OnLoad()
{
    HIVIEW_LOGI("load privacy controller.");
}

bool PrivacyController::OnEvent(std::shared_ptr<Event>& event)
{
    auto sysEvent = std::static_pointer_cast<SysEvent>(event);
    if (sysEvent == nullptr) {
        return false;
    }
    if (!PrivacyManager::IsUeEnabled() && StringUtil::EndWith(sysEvent->domain_, "_UE")) {
        sysEvent->preserve_ = false;
    }
    return true;
}
} // namespace HiviewDFX
} // namespace OHOS
