/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#ifndef OHOS_HIVIEWDFX_SMALL_SYS_EVENT_SERVICE_H
#define OHOS_HIVIEWDFX_SMALL_SYS_EVENT_SERVICE_H

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "event_loop.h"
#include "iproxy_server.h"
#include "message.h"
#include "query_argument.h"
#include "samgr_lite.h"
#include "service.h"
#include "serializer.h"
#include "sys_event.h"
#include "sys_event_query_rule.h"
#include "sys_event_rule.h"

namespace OHOS {
namespace HiviewDFX {

struct SysEventServiceDefaultApi {
    INHERIT_SERVER_IPROXY;
};

struct SysEventServiceSmall {
    INHERIT_SERVICE;
    INHERIT_IUNKNOWNENTRY(SysEventServiceDefaultApi);
    Identity identity;
};

struct SysEventListener {
    SvcIdentity callback;
    int32_t uid = 0;
    std::vector<SysEventRule> rules;
};

class SysEventServiceSmallImpl {
public:
    static SysEventServiceSmallImpl& GetInstance();
    ~SysEventServiceSmallImpl() = default;

    void OnSysEvent(std::shared_ptr<SysEvent>& event);

    int32_t Invoke(int funcId, void* origin, IpcIo* req, IpcIo* reply);

private:
    SysEventServiceSmallImpl() = default;

    int32_t HandleAddListener(IpcIo* req, IpcIo* reply);
    int32_t HandleRemoveListener(IpcIo* req, IpcIo* reply);
    int32_t HandleQuery(IpcIo* req, IpcIo* reply);

    int32_t ReadListenerRules(IpcIo* req, std::vector<SysEventRule>& rules);
    int32_t SaveListener(const SvcIdentity& callback, std::vector<SysEventRule> rules, int32_t uid);
    int32_t ReadQueryRules(IpcIo* req, std::vector<SysEventQueryRule>& rules);
    void ExecuteQueryRules(const QueryArgument& arg, const std::vector<SysEventQueryRule>& rules,
        int32_t uid, std::vector<SysEvent>& results);

    bool MatchRules(const std::vector<SysEventRule>& rules, const std::string& domain,
        const std::string& eventName, const std::string& tag, int32_t eventType) const;
    bool NotifyListener(const SysEventListener& listener, std::shared_ptr<SysEvent>& event);
    bool NotifyQueryResult(const SvcIdentity& callback, int32_t reason,
        std::vector<SysEvent>& events);

    void RemoveDeadListener(const SvcIdentity& callback);
    bool HasAccessPermission() const;

private:
    std::mutex listenersMutex_;
    std::vector<SysEventListener> listeners_;
};

extern const char* SYS_EVENT_SERVICE_NAME;

} // namespace HiviewDFX
} // namespace OHOS

#endif // OHOS_HIVIEWDFX_SMALL_SYS_EVENT_SERVICE_H
