/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
 * Description: event reporter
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

#ifndef HIVIEW_ENGINE_EVENT_REPORTER
#define HIVIEW_ENGINE_EVENT_REPORTER

#include <string>

namespace OHOS {
namespace HiviewDFX {
constexpr char DOMAIN_LOG_SVC[] = "HIVIEW_LOG_SVC";
class EventReporter {
public:
    static void ReportFaultLogPackMaintainInfo();
};
} // namespace HiviewDFX
} // OHOS
#endif // HIVIEW_ENGINE_EVENT_REPORTER
