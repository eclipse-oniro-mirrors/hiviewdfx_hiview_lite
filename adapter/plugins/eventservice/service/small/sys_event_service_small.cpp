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

#include "sys_event_service_small.h"

#include <algorithm>
#include <regex.h>
#include <utility>

#include "event_json_parser.h"
#include "hiview_logger.h"
#include "query_argument.h"
#include "ohos_errno.h"
#include "ohos_init.h"
#include "ipc_skeleton.h"
#include "ret_code.h"
#include "rpc_errno.h"
#include "sys_event_query_wrapper.h"
#include "sys_event_sequence_mgr.h"
#include "type/base_types.h"

#ifdef HIVIEW_SMALL_PERMISSION_LITE
#include "pms.h"
#endif

using namespace std;
using namespace OHOS::HiviewDFX::EventStore;

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("HiView-SysEventServiceSmall");

namespace {
constexpr size_t WATCH_RULE_CNT_LIMIT = 20;  // count of listener rule for each watcher
constexpr size_t WATCHER_TOTAL_CNT_LIMIT = 30;  // count of total watches
constexpr size_t QUERY_RULE_CNT_LIMIT = 100;  // count of query rule limits in query
constexpr size_t REGEX_LEN_LIMIT = 32;  // max(domainLen, nameLen, tagLen)
constexpr int32_t HID_ROOT = 0;
constexpr int32_t HID_SHELL = 2000;
constexpr int32_t HID_OHOS = 1000;
constexpr uint32_t EVENT_PUSH_CODE = 0;
constexpr uint32_t QUERY_RESULT_CODE = 1;

/* funcId, align with client side proxy in hievent_lite small adapter */
enum SysEventServiceFuncId {
    FUNC_ADD_LISTENER = 0,
    FUNC_REMOVE_LISTENER = 1,
    FUNC_QUERY = 2,
};

bool IsMatchedWithRegex(const string& rule, const string& match)
{
    if (rule.empty()) {
        return true;
    }
    if (rule.length() > REGEX_LEN_LIMIT) {
        return false;
    }
    regex_t regex;
    int ret = regcomp(&regex, rule.c_str(), REG_EXTENDED);
    if (ret != REG_OK) {
        regfree(&regex);
        return false;
    }
    ret = regexec(&regex, match.c_str(), 0, nullptr, 0);
    regfree(&regex);
    return (ret == REG_OK);
}

bool MatchContent(int type, const string& rule, const string& match)
{
    if (match.empty()) {
        return false;
    }
    switch (type) {
        case RuleType::WHOLE_WORD:
            return rule.empty() || match.compare(rule) == 0;
        case RuleType::PREFIX:
            return rule.empty() || match.find(rule) == 0;
        case RuleType::REGULAR:
            return IsMatchedWithRegex(rule, match);
        default:
            HIVIEW_LOGE("invalid rule type %{public}d.", type);
            return false;
    }
}

bool MatchEventType(uint32_t rule, int32_t match)
{
    return rule == DEFAULT_EVENT_TYPE || rule == static_cast<uint32_t>(match);
}

bool IsMatchedRule(const SysEventRule& rule, const string& domain,
    const string& eventName, const string& tag, int32_t eventType)
{
    if (rule.tag.empty()) {
        return MatchContent(rule.ruleType, rule.domain, domain) &&
            MatchContent(rule.ruleType, rule.eventName, eventName) &&
            MatchEventType(rule.eventType, eventType);
    }
    return MatchContent(rule.ruleType, rule.tag, tag) &&
        MatchEventType(rule.eventType, eventType);
}

bool IsValidCallback(const SvcIdentity& callback)
{
    return callback.handle != IPC_INVALID_HANDLE;
}

bool IsSvcIdentityEqual(const SvcIdentity& lhs, const SvcIdentity& rhs)
{
    return lhs.handle == rhs.handle && lhs.token == rhs.token && lhs.cookie == rhs.cookie;
}
} // namespace

const char* SYS_EVENT_SERVICE_NAME = "SysEventService";

SysEventServiceSmallImpl& SysEventServiceSmallImpl::GetInstance()
{
    static SysEventServiceSmallImpl instance;
    return instance;
}

static const char* GetServiceName(Service* service)
{
    (void)service;
    return SYS_EVENT_SERVICE_NAME;
}

static BOOL Initialize(Service* service, Identity identity)
{
    SysEventServiceSmall* svc = reinterpret_cast<SysEventServiceSmall*>(service);
    svc->identity = identity;
    HIVIEW_LOGI("Initialize SysEventService! Identity<%d, %d>", identity.serviceId, identity.featureId);
    return TRUE;
}

static BOOL MessageHandle(Service* service, Request* msg)
{
    (void)service;
    (void)msg;
    return TRUE;
}

static TaskConfig GetTaskConfig(Service* service)
{
    (void)service;
    TaskConfig config = {LEVEL_HIGH, PRI_BELOW_NORMAL, 0x800, 20, SHARED_TASK};
    return config;
}

static int32_t Invoke(IServerProxy* iProxy, int funcId, void* origin, IpcIo* req, IpcIo* reply)
{
    (void)iProxy;
    (void)origin;
    return SysEventServiceSmallImpl::GetInstance().Invoke(funcId, origin, req, reply);
}

static SysEventServiceSmall g_sysEventService = {
    .GetName = GetServiceName,
    .Initialize = Initialize,
    .MessageHandle = MessageHandle,
    .GetTaskConfig = GetTaskConfig,
    SERVER_IPROXY_IMPL_BEGIN,
    .Invoke = Invoke,
    IPROXY_END,
};

static void Init(void)
{
    SAMGR_GetInstance()->RegisterService((Service*)&g_sysEventService);
    SAMGR_GetInstance()->RegisterDefaultFeatureApi(SYS_EVENT_SERVICE_NAME, GET_IUNKNOWN(g_sysEventService));
}

SYSEX_SERVICE_INIT(Init);

void SysEventServiceSmallImpl::StartService()
{
    /* samgr_lite 服务注册由 SYSEX_SERVICE_INIT(Init) 完成，
       此处仅保证与standard SysEventServiceAdapter 接口面一致 */
    HIVIEW_LOGI("SysEventServiceSmall start.");
}

void SysEventServiceSmallImpl::SetWorkLoop(std::shared_ptr<EventLoop> looper)
{
    (void)looper;
    /* small 设备事件监听/查询为异步回推，无事件循环订阅任务，保持空实现 */
}

int32_t SysEventServiceSmallImpl::Invoke(int funcId, void* origin, IpcIo* req, IpcIo* reply)
{
    (void)origin;
    if (req == nullptr || reply == nullptr) {
        HIVIEW_LOGE("invalid param in invoke.");
        return ERR_INVALID_PARAM;
    }
    switch (funcId) {
        case FUNC_ADD_LISTENER:
            return HandleAddListener(req, reply);
        case FUNC_REMOVE_LISTENER:
            return HandleRemoveListener(req, reply);
        case FUNC_QUERY:
            return HandleQuery(req, reply);
        default:
            HIVIEW_LOGE("invalid funcId %{public}d.", funcId);
            return ERR_INVALID_PARAM;
    }
}

int32_t SysEventServiceSmallImpl::ReadListenerRules(IpcIo* req, vector<SysEventRule>& rules)
{
    uint32_t ruleNum = 0;
    if (!ReadUint32(req, &ruleNum)) {
        return ERR_CAN_NOT_READ_PARCEL;
    }
    if (ruleNum > WATCH_RULE_CNT_LIMIT) {
        HIVIEW_LOGE("too many watch rules: %{public}u.", ruleNum);
        return ERR_TOO_MANY_WATCH_RULES;
    }
    rules.reserve(ruleNum);
    for (uint32_t i = 0; i < ruleNum; ++i) {
        SysEventRule rule;
        if (!SysEventRule::Unmarshalling(*req, rule)) {
            HIVIEW_LOGE("failed to read listener rule.");
            return ERR_CAN_NOT_READ_PARCEL;
        }
        rules.emplace_back(move(rule));
    }
    return IPC_CALL_SUCCEED;
}

int32_t SysEventServiceSmallImpl::SaveListener(const SvcIdentity& callback, vector<SysEventRule> rules,
    int32_t uid)
{
    lock_guard<mutex> lock(listenersMutex_);
    for (auto& listener : listeners_) {
        if (IsSvcIdentityEqual(listener.callback, callback)) {
            listener.uid = uid;
            listener.rules = move(rules);
            HIVIEW_LOGI("listener uid %{public}d updated rules.", uid);
            return IPC_CALL_SUCCEED;
        }
    }
    if (listeners_.size() >= WATCHER_TOTAL_CNT_LIMIT) {
        HIVIEW_LOGE("too many watchers.");
        return ERR_TOO_MANY_WATCHERS;
    }
    SysEventListener listener;
    listener.callback = callback;
    listener.uid = uid;
    listener.rules = move(rules);
    listeners_.emplace_back(move(listener));
    HIVIEW_LOGI("add listener uid %{public}d, total %{public}zu.", uid, listeners_.size());
    return IPC_CALL_SUCCEED;
}

int32_t SysEventServiceSmallImpl::HandleAddListener(IpcIo* req, IpcIo* reply)
{
    if (!HasAccessPermission()) {
        return ERR_NO_PERMISSION;
    }
    vector<SysEventRule> rules;
    int32_t errCode = ReadListenerRules(req, rules);
    if (errCode != IPC_CALL_SUCCEED) {
        return errCode;
    }
    SvcIdentity callback;
    if (!ReadRemoteObject(req, &callback) || !IsValidCallback(callback)) {
        HIVIEW_LOGE("failed to read listener callback.");
        return ERR_LISTENER_NOT_EXIST;
    }
    // 以内核binder事务的调用方pid覆写token：同一二进制多进程实例的cookie（stub地址）
    // 数值相同，仅靠handle+cookie区分订阅者不可靠（存在碰撞覆盖、多窗口只有一个
    // 收到事件的问题）；token取调用方pid后SvcIdentity标识进程唯一（对齐standard
    // 侧ListenerInfo记录GetCallingPid的区分维度）
    callback.token = static_cast<uint32_t>(GetCallingPid());
    errCode = SaveListener(callback, move(rules), static_cast<int32_t>(GetCallingUid()));
    if (errCode != IPC_CALL_SUCCEED) {
        return errCode;
    }
    WriteInt32(reply, IPC_CALL_SUCCEED);
    return IPC_CALL_SUCCEED;
}

int32_t SysEventServiceSmallImpl::HandleRemoveListener(IpcIo* req, IpcIo* reply)
{
    if (!HasAccessPermission()) {
        return ERR_NO_PERMISSION;
    }
    SvcIdentity callback;
    if (!ReadRemoteObject(req, &callback)) {
        HIVIEW_LOGE("failed to read listener callback.");
        return ERR_LISTENER_NOT_EXIST;
    }
    // 与HandleAddListener对称：覆写token为调用方pid，保证与存储项（Add时已覆写）匹配
    callback.token = static_cast<uint32_t>(GetCallingPid());
    lock_guard<mutex> lock(listenersMutex_);
    for (auto iter = listeners_.begin(); iter != listeners_.end(); ++iter) {
        if (IsSvcIdentityEqual(iter->callback, callback)) {
            listeners_.erase(iter);
            HIVIEW_LOGI("remove listener, total %{public}zu.", listeners_.size());
            WriteInt32(reply, IPC_CALL_SUCCEED);
            return IPC_CALL_SUCCEED;
        }
    }
    HIVIEW_LOGD("listener not exist.");
    return ERR_LISTENER_NOT_EXIST;
}

int32_t SysEventServiceSmallImpl::ReadQueryRules(IpcIo* req, vector<SysEventQueryRule>& rules)
{
    uint32_t ruleNum = 0;
    if (!ReadUint32(req, &ruleNum)) {
        return ERR_CAN_NOT_READ_PARCEL;
    }
    if (ruleNum > QUERY_RULE_CNT_LIMIT) {
        HIVIEW_LOGE("too many query rules: %{public}u.", ruleNum);
        return ERR_TOO_MANY_QUERY_RULES;
    }
    rules.reserve(ruleNum);
    for (uint32_t i = 0; i < ruleNum; ++i) {
        SysEventQueryRule rule;
        if (!SysEventQueryRule::Unmarshalling(*req, rule)) {
            HIVIEW_LOGE("failed to read query rule.");
            return ERR_CAN_NOT_READ_PARCEL;
        }
        rules.emplace_back(move(rule));
    }
    return IPC_CALL_SUCCEED;
}

void SysEventServiceSmallImpl::ExecuteQueryRules(const QueryArgument& arg,
    const vector<SysEventQueryRule>& rules, int32_t uid, vector<SysEvent>& results)
{
    if (arg.maxEvents == 0) {
        return;
    }
    for (const auto& rule : rules) {
        vector<string> eventNames;
        for (const auto& name : rule.eventList) {
            eventNames.push_back(name);
        }
        SysEventQueryWrapper query(rule.domain, eventNames, rule.eventType, arg.toSeq, arg.fromSeq);
        ResultSet resultSet = query.Execute(arg.maxEvents, { true, true },
            make_pair(uid, string("")), nullptr);
        if (resultSet.GetErrCode() != SUCCEED) {
            HIVIEW_LOGW("query failed, errCode %{public}d.", resultSet.GetErrCode());
        }
        while (resultSet.HasNext()) {
            results.emplace_back(move(*resultSet.Next()));
        }
    }
}

int32_t SysEventServiceSmallImpl::HandleQuery(IpcIo* req, IpcIo* reply)
{
    if (!HasAccessPermission()) {
        return ERR_NO_PERMISSION;
    }
    QueryArgument arg;
    if (!QueryArgument::Unmarshalling(*req, arg)) {
        return ERR_CAN_NOT_READ_PARCEL;
    }
    vector<SysEventQueryRule> rules;
    int32_t errCode = ReadQueryRules(req, rules);
    if (errCode != IPC_CALL_SUCCEED) {
        return errCode;
    }
    SvcIdentity callback;
    if (!ReadRemoteObject(req, &callback) || !IsValidCallback(callback)) {
        HIVIEW_LOGE("failed to read query callback.");
        return ERR_LISTENER_NOT_EXIST;
    }

    vector<SysEvent> results;
    ExecuteQueryRules(arg, rules, static_cast<int32_t>(GetCallingUid()), results);

    /* 查询结果通过异步回推给客户端，同步reply只回错误码 */
    if (!NotifyQueryResult(callback, errCode, results)) {
        HIVIEW_LOGW("failed to send query result.");
        errCode = ERR_CAN_NOT_SEND_REQ;
    }
    WriteInt32(reply, errCode);
    return errCode;
}

void SysEventServiceSmallImpl::OnSysEvent(std::shared_ptr<SysEvent>& event)
{
    if (event == nullptr) {
        HIVIEW_LOGE("sys event is nullptr.");
        return;
    }
    string domain = event->domain_;
    string eventName = event->eventName_;
    string tag = event->GetTag();
    int32_t eventType = event->eventType_;
    lock_guard<mutex> lock(listenersMutex_);
    for (auto& listener : listeners_) {
        if (!MatchRules(listener.rules, domain, eventName, tag, eventType)) {
            continue;
        }
        NotifyListener(listener, event);
    }
}

bool SysEventServiceSmallImpl::MatchRules(const vector<SysEventRule>& rules, const string& domain,
    const string& eventName, const string& tag, int32_t eventType) const
{
    return any_of(rules.begin(), rules.end(), [domain, eventName, tag, eventType](const SysEventRule& rule) {
        return IsMatchedRule(rule, domain, eventName, tag, eventType);
    });
}

void SysEventServiceSmallImpl::NotifyListener(const SysEventListener& listener, std::shared_ptr<SysEvent>& event)
{
    IpcIo io;
    uint8_t buffer[MAX_IO_SIZE];
    IpcIoInit(&io, buffer, sizeof(buffer), 0);
    string jsonStr = event->AsJsonStr();
    WriteString(&io, event->domain_.c_str());
    WriteString(&io, event->eventName_.c_str());
    WriteUint32(&io, static_cast<uint32_t>(event->eventType_));
    WriteString(&io, jsonStr.c_str());
    WriteInt64(&io, event->GetSeq());
    MessageOption option;
    MessageOptionInit(&option);
    option.flags = TF_OP_ASYNC;
    if (SendRequest(listener.callback, EVENT_PUSH_CODE, &io, nullptr, option, nullptr) != 0) {
        HIVIEW_LOGW("failed to push event to listener.");
        RemoveDeadListener(listener.callback);
    }
}

void SysEventServiceSmallImpl::RemoveDeadListener(const SvcIdentity& callback)
{
    lock_guard<mutex> lock(listenersMutex_);
    for (auto iter = listeners_.begin(); iter != listeners_.end(); ++iter) {
        if (IsSvcIdentityEqual(iter->callback, callback)) {
            HIVIEW_LOGI("remove dead listener.");
            listeners_.erase(iter);
            return;
        }
    }
}

bool SysEventServiceSmallImpl::HasAccessPermission() const
{
    /* small设备权限模型：permission_lite未默认装配（small_system.json仅device_auth/huks），
       当前以uid白名单为主（系统进程uid<=1000及shell uid=2000放行），
       第三方应用需产品侧装配permission_lite并开启HIVIEW_SMALL_PERMISSION_LITE后
       才走CheckPermissionStat校验（映射standard的READ_DFX_SYSEVENT） */
    int32_t uid = static_cast<int32_t>(GetCallingUid());
    if (uid <= HID_OHOS || uid == HID_SHELL) {
        return true;
    }
#ifdef HIVIEW_SMALL_PERMISSION_LITE
    return CheckPermissionStat(uid, "ohos.permission.READ_DFX_SYSEVENT") == GRANTED;
#else
    return false;
#endif
}

bool SysEventServiceSmallImpl::NotifyQueryResult(const SvcIdentity& callback, int32_t reason,
    vector<SysEvent>& events)
{
    IpcIo io;
    uint8_t buffer[MAX_IO_SIZE];
    IpcIoInit(&io, buffer, sizeof(buffer), 0);
    WriteInt32(&io, reason);
    WriteInt32(&io, static_cast<int32_t>(events.size()));
    for (auto& event : events) {
        string jsonStr = event.AsJsonStr();
        WriteString(&io, event.domain_.c_str());
        WriteString(&io, event.eventName_.c_str());
        WriteInt32(&io, event.eventType_);
        WriteString(&io, jsonStr.c_str());
        WriteInt64(&io, event.GetSeq());
    }
    WriteInt64(&io, SysEventSequenceManager::GetInstance().GetSequence());
    MessageOption option;
    MessageOptionInit(&option);
    option.flags = TF_OP_ASYNC;
    return SendRequest(callback, QUERY_RESULT_CODE, &io, nullptr, option, nullptr) == 0;
}
} // namespace HiviewDFX
} // namespace OHOS
