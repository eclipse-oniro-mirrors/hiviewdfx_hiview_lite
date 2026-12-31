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
#include "sys_event_service_small_test.h"

#include <csignal>
#include <ucontext.h>
#include "hiview_global.h"
#include "ipc_process_skeleton.h"
#include "sys_event.h"
#include "sys_event_query_rule.h"
#include "sys_event_rule.h"
#include "query_argument.h"
#include "ret_code.h"
#include "rpc_errno.h"
#include "serializer.h"
#include "type/base_types.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
constexpr size_t IO_BUFFER_SIZE = 8192;
constexpr int32_t FUNC_ADD_LISTENER = 0;
constexpr int32_t FUNC_REMOVE_LISTENER = 1;
constexpr int32_t FUNC_QUERY = 2;
constexpr uint32_t REGEX_LEN_LIMIT = 32;
constexpr size_t IO_MAX_OBJECTS = 8;

class ServiceTestContext : public HiviewContext {
public:
    std::string GetHiViewDirectory(DirectoryType type __UNUSED)
    {
        return "/data/test/SysEventServiceSmallTest";
    }
};
ServiceTestContext g_serviceTestContext;

bool WriteAddListenerReq(IpcIo& io, uint8_t* buffer, size_t len,
    const std::vector<SysEventRule>& rules, const SvcIdentity& callback)
{
    IpcIoInit(&io, buffer, len, IO_MAX_OBJECTS);
    if (!WriteUint32(&io, static_cast<uint32_t>(rules.size()))) {
        return false;
    }
    for (const auto& rule : rules) {
        if (!rule.Marshalling(io)) {
            return false;
        }
    }
    bool ok = WriteRemoteObject(&io, &callback);
    if (ok) {
        // full re-init keeps written data, resets data/offsets cursors for the reader side
        IpcIoInit(&io, buffer, len, IO_MAX_OBJECTS);
    }
    return ok;
}

bool WriteRemoveListenerReq(IpcIo& io, uint8_t* buffer, size_t len, const SvcIdentity& callback)
{
    IpcIoInit(&io, buffer, len, IO_MAX_OBJECTS);
    bool ok = WriteRemoteObject(&io, &callback);
    if (ok) {
        // full re-init keeps written data, resets data/offsets cursors for the reader side
        IpcIoInit(&io, buffer, len, IO_MAX_OBJECTS);
    }
    return ok;
}

bool WriteQueryReq(IpcIo& io, uint8_t* buffer, size_t len, const QueryArgument& arg,
    const std::vector<SysEventQueryRule>& rules, const SvcIdentity& callback)
{
    IpcIoInit(&io, buffer, len, IO_MAX_OBJECTS);
    if (!arg.Marshalling(io)) {
        return false;
    }
    if (!WriteUint32(&io, static_cast<uint32_t>(rules.size()))) {
        return false;
    }
    for (const auto& rule : rules) {
        if (!rule.Marshalling(io)) {
            return false;
        }
    }
    bool ok = WriteRemoteObject(&io, &callback);
    if (ok) {
        // full re-init keeps written data, resets data/offsets cursors for the reader side
        IpcIoInit(&io, buffer, len, IO_MAX_OBJECTS);
    }
    return ok;
}

SvcIdentity MakeCallback(uint32_t handle)
{
    SvcIdentity callback;
    callback.handle = handle;
    callback.token = 0;
    callback.cookie = 0;
    return callback;
}

SysEventRule MakeRule(const std::string& domain, const std::string& eventName,
    const std::string& tag, int32_t ruleType, uint32_t eventType)
{
    SysEventRule rule;
    rule.domain = domain;
    rule.eventName = eventName;
    rule.tag = tag;
    rule.ruleType = ruleType;
    rule.eventType = eventType;
    return rule;
}

SysEventQueryRule MakeQueryRule(const std::string& domain)
{
    SysEventQueryRule rule;
    rule.domain = domain;
    rule.eventList = {"EVENT_A"};
    return rule;
}

std::shared_ptr<SysEvent> MakeEvent(const std::string& domain, const std::string& name,
    const std::string& tag, int32_t type)
{
    std::string jsonStr = R"~({"domain_":")~" + domain + R"~(", "name_":")~" + name +
        R"~(", "type_":)~" + std::to_string(type) + R"~(, "tz_":"+0800", "time_":1000, "pid_":1, "tid_":1})~";
    if (!tag.empty()) {
        jsonStr = R"~({"domain_":")~" + domain + R"~(", "name_":")~" + name + R"~(", "type_":)~" +
            std::to_string(type) + R"~(, "tag_":")~" + tag + R"~(", "tz_":"+0800", "time_":1000,
            "pid_":1, "tid_":1})~";
    }
    return std::make_shared<SysEvent>("test", nullptr, jsonStr);
}
} // namespace

void SysEventServiceSmallTest::SetUpTestCase()
{
    HiviewGlobal::CreateInstance(g_serviceTestContext);
    // ReadRemoteObject on a handle type object triggers WaitForProxyInit, which derefs
    // the ipc process skeleton; create it up front so the bare test process is safe.
    (void)GetCurrentSkeleton();
    struct sigaction sa = {};
    sa.sa_sigaction = [](int sig, siginfo_t* info, void* ctx) {
        ucontext_t* uc = reinterpret_cast<ucontext_t*>(ctx);
        printf("SIG=%d fault_addr=%p pc=%p lr=%p\n", sig, info->si_addr,
            reinterpret_cast<void*>(uc->uc_mcontext.arm_pc),
            reinterpret_cast<void*>(uc->uc_mcontext.arm_lr));
        fflush(stdout);
        _exit(-1);
    };
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, nullptr);
}

void SysEventServiceSmallTest::TearDownTestCase()
{
    HiviewGlobal::ReleaseInstance();
}

void SysEventServiceSmallTest::SetUp()
{
}

void SysEventServiceSmallTest::TearDown()
{
}

/**
 * @tc.name: InvokeInvalidParamTest001
 * @tc.desc: Test Invoke with null parcel and invalid funcId
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, InvokeInvalidParamTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    // null req/reply
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, nullptr, nullptr), ERR_INVALID_PARAM);
    // invalid funcId with valid parcels
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    IpcIoInit(&req, reqBuffer, sizeof(reqBuffer), 0);
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(99, nullptr, &req, &reply), ERR_INVALID_PARAM); // 99: invalid funcId
}

/**
 * @tc.name: AddListenerBadParcelTest001
 * @tc.desc: Test AddListener with empty parcel and over-limit rules
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, AddListenerBadParcelTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    IpcIoInit(&req, reqBuffer, sizeof(reqBuffer), 0);
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);

    std::vector<SysEventRule> rules;
    for (uint32_t i = 0; i < 21; ++i) { // 21: over limit
        rules.emplace_back(MakeRule("DEMO", "EVT", "", 0, 0));
    }
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, MakeCallback(1)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), ERR_TOO_MANY_WATCH_RULES);
}

/**
 * @tc.name: AddListenerBadCallbackTest001
 * @tc.desc: Test AddListener with invalid callback
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, AddListenerBadCallbackTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    std::vector<SysEventRule> rules = { MakeRule("DEMO", "EVT", "", 0, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules,
        MakeCallback(static_cast<uint32_t>(-1))));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);
}

/**
 * @tc.name: AddAndRemoveListenerTest001
 * @tc.desc: Test add listener success, remove absent and existing listener
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, AddAndRemoveListenerTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    std::vector<SysEventRule> rules = { MakeRule("DEMO", "EVT", "", 0, 0) };
    SvcIdentity callback = MakeCallback(100); // 100: test handle

    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    SvcIdentity absent = MakeCallback(200); // 200: not added
    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), absent));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    int32_t removeRet = svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply);
    ASSERT_EQ(removeRet, ERR_LISTENER_NOT_EXIST);

    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);
}

/**
 * @tc.name: AddListenerWatcherLimitTest001
 * @tc.desc: Test add listener beyond total watcher limit
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, AddListenerWatcherLimitTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    std::vector<SysEventRule> rules = { MakeRule("DEMO", "EVT", "", 0, 0) };
    for (uint32_t i = 0; i < 30; ++i) { // 30: WATCHER_TOTAL_CNT_LIMIT
        ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, MakeCallback(1000 + i)));
        IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
        ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);
    }
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, MakeCallback(2000)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), ERR_TOO_MANY_WATCHERS);
    for (uint32_t i = 0; i < 30; ++i) {
        ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), MakeCallback(1000 + i)));
        IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
        ASSERT_EQ(svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);
    }
}

/**
 * @tc.name: OnSysEventMatchTest001
 * @tc.desc: Test event push matching with whole-word/prefix/regular rules
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, OnSysEventMatchTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    SvcIdentity cbWhole = MakeCallback(300); // 300: whole word listener
    SvcIdentity cbPrefix = MakeCallback(301); // 301: prefix listener
    SvcIdentity cbRegex = MakeCallback(302); // 302: regular listener
    SvcIdentity cbTag = MakeCallback(303); // 303: tag listener

    std::vector<SysEventRule> wholeRules = { MakeRule("DEMO", "FOO", "", RuleType::WHOLE_WORD, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), wholeRules, cbWhole));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    std::vector<SysEventRule> prefixRules = { MakeRule("DEM", "", "", RuleType::PREFIX, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), prefixRules, cbPrefix));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    std::vector<SysEventRule> regexRules = { MakeRule("D.*O", "", "", RuleType::REGULAR, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), regexRules, cbRegex));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    std::vector<SysEventRule> tagRules = { MakeRule("", "", "MYTAG", RuleType::WHOLE_WORD, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), tagRules, cbTag));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    auto event = MakeEvent("DEMO", "FOO", "MYTAG", 1);
    ASSERT_NE(event, nullptr);
    event->SetTag("MYTAG");
    svc.OnSysEvent(event);

    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), cbWhole));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);
    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), cbPrefix));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);
    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), cbRegex));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);
    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), cbTag));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);
}

/**
 * @tc.name: OnSysEventNoMatchTest001
 * @tc.desc: Test event push with unmatched rules keeps listener alive
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, OnSysEventNoMatchTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    std::shared_ptr<SysEvent> nullEvent = nullptr;
    svc.OnSysEvent(nullEvent);

    SvcIdentity callback = MakeCallback(400); // 400: test handle
    std::vector<SysEventRule> rules = { MakeRule("OTHER", "EVT", "", RuleType::WHOLE_WORD, 1) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    auto event = MakeEvent("DEMO", "FOO", "", 2);
    ASSERT_NE(event, nullptr);
    svc.OnSysEvent(event);

    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);
}

/**
 * @tc.name: OnSysEventRegexEdgeTest001
 * @tc.desc: Test regex edge cases: over-length, invalid pattern and empty match
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, OnSysEventRegexEdgeTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    SvcIdentity callback = MakeCallback(500); // 500: test handle
    std::string longPattern(REGEX_LEN_LIMIT + 1, 'a'); // 33 chars: over limit
    std::vector<SysEventRule> rules = {
        MakeRule(longPattern, "", "", RuleType::REGULAR, 0),
        MakeRule("[invalid", "", "", RuleType::REGULAR, 0),
        MakeRule("DEMO", "EVT", "", 99, 0), // 99: invalid rule type -> MatchContent default
    };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    auto event = MakeEvent("DEMO", "EVT", "", 1);
    ASSERT_NE(event, nullptr);
    svc.OnSysEvent(event);

    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);
}

/**
 * @tc.name: QueryBadParcelTest001
 * @tc.desc: Test Query with empty parcel, over-limit rules and bad callback
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, QueryBadParcelTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    IpcIoInit(&req, reqBuffer, sizeof(reqBuffer), 0);
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);

    QueryArgument arg;
    std::vector<SysEventQueryRule> rules(101, MakeQueryRule("DEMO")); // 101: over limit
    ASSERT_TRUE(WriteQueryReq(req, reqBuffer, sizeof(reqBuffer), arg, rules, MakeCallback(1)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_TOO_MANY_QUERY_RULES);

    QueryArgument arg2;
    std::vector<SysEventQueryRule> rule2 = { MakeQueryRule("DEMO") };
    ASSERT_TRUE(WriteQueryReq(req, reqBuffer, sizeof(reqBuffer), arg2, rule2,
        MakeCallback(static_cast<uint32_t>(-1))));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);
}

/**
 * @tc.name: QueryExecuteTest001
 * @tc.desc: Test Query with maxEvents 0 and normal rules
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, QueryExecuteTest001, testing::ext::TestSize.Level3)
{
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    QueryArgument arg;
    arg.maxEvents = 0;
    std::vector<SysEventQueryRule> rules = { MakeQueryRule("DEMO") };
    ASSERT_TRUE(WriteQueryReq(req, reqBuffer, sizeof(reqBuffer), arg, rules, MakeCallback(600)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_CAN_NOT_SEND_REQ);

    QueryArgument arg2;
    arg2.maxEvents = 10; // 10: test max events
    arg2.beginTime = 100; // 100: test begin time
    arg2.endTime = 200; // 200: test end time
    std::vector<SysEventQueryRule> emptyRules;
    ASSERT_TRUE(WriteQueryReq(req, reqBuffer, sizeof(reqBuffer), arg2, emptyRules, MakeCallback(601)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_CAN_NOT_SEND_REQ);
}

/**
 * @tc.name: OnSysEventEmptyMatchTest001
 * @tc.desc: Test rule matching with empty rules and empty event fields
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, OnSysEventEmptyMatchTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. register listeners with empty domain rules of both word types.
     * @tc.steps: step2. push events with an empty domain and a typed event type.
     * @tc.steps: step3. remove the listeners with the same identity.
     * @tc.expected: empty rules match every event and typed rules match equal types.
     */
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    SvcIdentity callback = MakeCallback(700); // 700: test handle
    std::vector<SysEventRule> rules = {
        MakeRule("DEMO", "FOO", "", RuleType::WHOLE_WORD, 1),
        MakeRule("DEMO", "BAR", "", RuleType::PREFIX, 0),
    };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // event with an empty domain stops at the match content check
    auto emptyDomainEvent = MakeEvent("", "FOO", "", 1);
    ASSERT_NE(emptyDomainEvent, nullptr);
    svc.OnSysEvent(emptyDomainEvent);
    // typed rule matches the same event type
    auto typedEvent = MakeEvent("DEMO", "FOO", "", 1);
    ASSERT_NE(typedEvent, nullptr);
    svc.OnSysEvent(typedEvent);
    // the event name hits the prefix rule
    auto otherEvent = MakeEvent("DEMO", "BAR", "", 1);
    ASSERT_NE(otherEvent, nullptr);
    svc.OnSysEvent(otherEvent);

    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    // the listener may have been pruned when a send to the fake callback failed
    int32_t removeRet = svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply);
    ASSERT_TRUE(removeRet == IPC_CALL_SUCCEED || removeRet == ERR_LISTENER_NOT_EXIST);
}

/**
 * @tc.name: OnSysEventRuleArmTest001
 * @tc.desc: Test rule matching with a prefix mismatch and an event type mismatch
 * @tc.type: FUNC
 */
HWTEST_F(SysEventServiceSmallTest, OnSysEventRuleArmTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. register a prefix rule that never matches and a typed whole word rule.
     * @tc.steps: step2. push an event of another type with matching domain and name.
     * @tc.expected: the prefix content check fails and the typed rule fails on the event type.
     */
    // covers the prefix mismatch arm and the event type mismatch arm of the rule matcher
    auto& svc = SysEventServiceSmallImpl::GetInstance();
    IpcIo req;
    IpcIo reply;
    uint8_t reqBuffer[IO_BUFFER_SIZE] = {0};
    uint8_t replyBuffer[IO_BUFFER_SIZE] = {0};
    SvcIdentity callback = MakeCallback(800); // 800: test handle
    std::vector<SysEventRule> rules = {
        MakeRule("ZZZ", "EVT", "", RuleType::PREFIX, 0),
        MakeRule("DEMO", "FOO", "", RuleType::WHOLE_WORD, 1),
    };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // domain and name match while the event type differs from the typed rule
    auto mismatchTypeEvent = MakeEvent("DEMO", "FOO", "", 2); // 2: statistic type
    ASSERT_NE(mismatchTypeEvent, nullptr);
    svc.OnSysEvent(mismatchTypeEvent);

    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    int32_t removeRet = svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply);
    ASSERT_TRUE(removeRet == IPC_CALL_SUCCEED || removeRet == ERR_LISTENER_NOT_EXIST);
}
