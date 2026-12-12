/*
 * Copyright (c) 2021-2026 Huawei Device Co., Ltd.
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

#include "sys_event_service_adapter.h"

#include "event_loop.h"
#include "hiview_logger.h"
#include "sys_event_service_small.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("HiView-SysEventServiceAdapter");
/* small设备：事件链通过本适配器接入samgr_lite版SysEventService（替代standard SA版） */
void SysEventServiceAdapter::StartService(SysEventServiceBase* service)
{
    (void)service;
    SysEventServiceSmallImpl::GetInstance().StartService();
}

void SysEventServiceAdapter::OnSysEvent(std::shared_ptr<SysEvent> &event)
{
    if (event == nullptr) {
        HIVIEW_LOGE("sys event is nullptr.");
        return;
    }
    SysEventServiceSmallImpl::GetInstance().OnSysEvent(event);
}

void SysEventServiceAdapter::SetWorkLoop(std::shared_ptr<EventLoop> looper)
{
    SysEventServiceSmallImpl::GetInstance().SetWorkLoop(looper);
}
}  // namespace HiviewDFX
}  // namespace OHOS
