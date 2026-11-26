/*
 * Copyright (c) 2021 Huawei Device Co., Ltd.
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
#include "hiview_service_adapter.h"

#include "hiview_logger.h"
#include "hiview_service.h"
namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("HiView-ServiceAdapter");
void HiviewServiceAdapter::StartService(HiviewService *service) const
{
    if (service == nullptr) {
        HIVIEW_LOGW("failed to start service.");
        return;
    }

    HIVIEW_LOGD("start service.");
    // 裁剪说明（设计文档4.5.4）：standard的HiviewServiceAbility对外能力（UCollect采集/
    // trace/CPU/内存/UI树等）随unified_collection整层裁剪，small下无SA对外接口，
    // 故不做samgr_lite注册；hiview服务端由main.cpp事件循环承载，事件查询/监听能力
    // 由SysEventService（sys_event_service_small）通过samgr_lite提供。
    (void)service;
}
}  // namespace HiviewDFX
}  // namespace OHOS
