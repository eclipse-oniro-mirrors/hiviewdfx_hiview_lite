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

#ifndef OHOS_HIVIEWDFX_SMALL_SYS_EVENT_RULE_H
#define OHOS_HIVIEWDFX_SMALL_SYS_EVENT_RULE_H

#include <cstdint>
#include <string>

#include "serializer.h"

namespace OHOS {
namespace HiviewDFX {
/* small设备协议层：与hievent_lite/small客户端对齐（IpcIo C接口），
   替代standard Parcel版（idl/include/sys_event_rule.h） */
class SysEventRule {
public:
    SysEventRule() {};
    SysEventRule(const std::string& domain, const std::string& eventName,
        const std::string& tag, uint32_t ruleType = 1, uint32_t eventType = 0)
        : domain(domain), eventName(eventName), tag(tag), ruleType(ruleType), eventType(eventType) {}
    ~SysEventRule() = default;

    bool Marshalling(IpcIo& io) const;
    static bool Unmarshalling(IpcIo& io, SysEventRule& rule);

    std::string domain;
    std::string eventName;
    std::string tag;
    uint32_t ruleType = 1;
    uint32_t eventType = 0;
};
} // namespace HiviewDFX
} // namespace OHOS

#endif // OHOS_HIVIEWDFX_SMALL_SYS_EVENT_RULE_H
