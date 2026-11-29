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

/* small设备事件服务端（samgr_lite Service），替代standard SysEventServiceOhos（SA）。
   设计文档4.6.1：SA -> samgr_lite 注册 + IpcIo分发 3 funcId + SvcIdentity回调 + permission_lite */
struct SysEventServiceSmall {
    INHERIT_SERVICE;
    INHERIT_IUNKNOWNENTRY(SysEventServiceDefaultApi);
    Identity identity;
};

/* 监听者：客户端注册的 SvcIdentity 回调（WriteRemoteObject 传入）+ 订阅规则 */
struct SysEventListener {
    SvcIdentity callback;
    int32_t uid = 0;
    std::vector<SysEventRule> rules;
};

class SysEventServiceSmallImpl {
public:
    static SysEventServiceSmallImpl& GetInstance();
    ~SysEventServiceSmallImpl() = default;

    /* 由 sys_event_service_adapter 调用（事件链） */
    void StartService();
    void OnSysEvent(std::shared_ptr<SysEvent>& event);
    void SetWorkLoop(std::shared_ptr<EventLoop> looper);

    /* samgr_lite IServerProxy::Invoke 分发入口 */
    int32_t Invoke(int funcId, void* origin, IpcIo* req, IpcIo* reply);

private:
    SysEventServiceSmallImpl() = default;

    int32_t HandleAddListener(IpcIo* req, IpcIo* reply);
    int32_t HandleRemoveListener(IpcIo* req, IpcIo* reply);
    int32_t HandleQuery(IpcIo* req, IpcIo* reply);

    /* HandleAddListener/HandleQuery 的参数解析与业务子步骤 */
    int32_t ReadListenerRules(IpcIo* req, std::vector<SysEventRule>& rules);
    int32_t SaveListener(const SvcIdentity& callback, std::vector<SysEventRule> rules, int32_t uid);
    int32_t ReadQueryRules(IpcIo* req, std::vector<SysEventQueryRule>& rules);
    void ExecuteQueryRules(const QueryArgument& arg, const std::vector<SysEventQueryRule>& rules,
        int32_t uid, std::vector<SysEvent>& results);

    bool MatchRules(const std::vector<SysEventRule>& rules, const std::string& domain,
        const std::string& eventName, const std::string& tag, int32_t eventType) const;
    void NotifyListener(const SysEventListener& listener, std::shared_ptr<SysEvent>& event);
    bool NotifyQueryResult(const SvcIdentity& callback, int32_t reason,
        std::vector<SysEvent>& events);

    void RemoveDeadListener(const SvcIdentity& callback);
    bool HasAccessPermission() const;

private:
    std::mutex listenersMutex_;
    std::vector<SysEventListener> listeners_;
};

/* small设备服务名（与hievent_lite/small客户端一致） */
extern const char* SYS_EVENT_SERVICE_NAME;

} // namespace HiviewDFX
} // namespace OHOS

#endif // OHOS_HIVIEWDFX_SMALL_SYS_EVENT_SERVICE_H
