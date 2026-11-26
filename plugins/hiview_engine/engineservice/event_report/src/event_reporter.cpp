/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
 * Description: report device info
 * Create: 2024-03-26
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

// 裁剪说明：standard的event_reporter.cpp还包含DEVICE_INFO上报（读/sys传感器等）、
// DEVICE_STATE/LOG_DIR_PARTITION/PERIOD_DFX等事件，属于REPORT_INFO_ENABLE/SA服务域，
// 本次迁移仅保留故障日志打包链需要的FAULTLOG_PACK_INFO维护信息上报。

#include "event_reporter.h"

#include "hisysevent.h"
#include "hiview_logger.h"

namespace OHOS {
namespace HiviewDFX {
void EventReporter::ReportFaultLogPackMaintainInfo()
{
    HiSysEventWrite(HiSysEvent::Domain::HIVIEWDFX, "FAULTLOG_PACK_INFO", HiSysEvent::EventType::FAULT);
}
}  // namespace HiviewDFX
}  // namespace OHOS
