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

#include "hiview_global.h"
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
// 超限规则用例(101条查询规则)需约6KB写入空间
constexpr size_t IO_BUFFER_SIZE = 8192;
constexpr int32_t FUNC_ADD_LISTENER = 0;
constexpr int32_t FUNC_REMOVE_LISTENER = 1;
constexpr int32_t FUNC_QUERY = 2;
constexpr uint32_t REGEX_LEN_LIMIT = 32; // IsMatchedWithRegex 的长度上限
// IpcIoInit 第4参为 binder 对象表容量: 写 callback(WriteRemoteObject)至少需要 1,
// 传 0 时 offsetsLeft=0, WriteRemoteObject 恒失败
constexpr size_t IO_MAX_OBJECTS = 8;

// 测试用 HiviewContext: ExecuteQueryRules 走 SysEventQueryWrapper 时
// 依赖 HiviewGlobal 单例提供 db 目录, 未初始化会空指针(同 SysEventSequenceMgrTest)
// 必须静态: SetUpTestCase 局部 context 在函数返回后销毁, HiviewGlobal 持悬垂指针
class ServiceTestContext : public HiviewContext {
public:
    std::string GetHiViewDirectory(DirectoryType type __UNUSED)
    {
        return "/data/test/SysEventServiceSmallTest";
    }
};
ServiceTestContext g_serviceTestContext;

// 构造 AddListener 请求: ruleNum + rules + callback
// lite IpcIo 读写共用 bufferCur 游标: 写完必须拨回起始位置, 否则产品端
// Invoke 读取时游标停在写入末尾, 读到未写入的 0 区域(handle 全为 0,
// 所有 listener 误判为同一订阅者)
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
        io.bufferCur = io.bufferBase;
    }
    return ok;
}

// 构造 RemoveListener 请求: callback
bool WriteRemoveListenerReq(IpcIo& io, uint8_t* buffer, size_t len, const SvcIdentity& callback)
{
    IpcIoInit(&io, buffer, len, IO_MAX_OBJECTS);
    bool ok = WriteRemoteObject(&io, &callback);
    if (ok) {
        io.bufferCur = io.bufferBase;
    }
    return ok;
}

// 构造 Query 请求: QueryArgument + query rules + callback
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
        io.bufferCur = io.bufferBase;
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
        // tag_ 字段影响 GetTag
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
    // 空 parcel: 全0 buffer 被当合法数据, ruleNum 读到 0, callback 读取失败
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);

    // 规则数超上限(20)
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
    // 无效 callback(handle = IPC_INVALID_HANDLE)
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

    // 添加成功
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // 重复添加同一 callback: 更新已有 listener 的规则
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // 删除不存在的 listener
    SvcIdentity absent = MakeCallback(200); // 200: not added
    ASSERT_TRUE(WriteRemoveListenerReq(req, reqBuffer, sizeof(reqBuffer), absent));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    int32_t removeRet = svc.Invoke(FUNC_REMOVE_LISTENER, nullptr, &req, &reply);
    printf("[diag] Remove(absent=200) ret=%d\n", removeRet); fflush(stdout);
    ASSERT_EQ(removeRet, ERR_LISTENER_NOT_EXIST);

    // 删除已存在的 listener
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
    // 注册 30 个(上限)不同 callback
    for (uint32_t i = 0; i < 30; ++i) { // 30: WATCHER_TOTAL_CNT_LIMIT
        ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, MakeCallback(1000 + i)));
        IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
        ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);
    }
    // 第 31 个失败
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, MakeCallback(2000)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), ERR_TOO_MANY_WATCHERS);
    // 清理: 移除前 30 个, 避免影响其它用例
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

    // 1. 全字匹配(tag 空: domain/eventName 路径)
    std::vector<SysEventRule> wholeRules = { MakeRule("DEMO", "FOO", "", RuleType::WHOLE_WORD, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), wholeRules, cbWhole));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // 2. 前缀匹配
    std::vector<SysEventRule> prefixRules = { MakeRule("DEM", "", "", RuleType::PREFIX, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), prefixRules, cbPrefix));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // 3. 正则匹配
    std::vector<SysEventRule> regexRules = { MakeRule("D.*O", "", "", RuleType::REGULAR, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), regexRules, cbRegex));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // 4. tag 匹配(事件类型精确匹配 FAULT=1... eventType 传 0 时 DEFAULT 放行)
    std::vector<SysEventRule> tagRules = { MakeRule("", "", "MYTAG", RuleType::WHOLE_WORD, 0) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), tagRules, cbTag));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // 触发事件: 匹配全部 4 个规则 -> NotifyListener(SendRequest 失败) -> RemoveDeadListener
    auto event = MakeEvent("DEMO", "FOO", "MYTAG", 1);
    ASSERT_NE(event, nullptr);
    // 真实管线中 tag_ 由 event_validator 校验时 SetTag(见 event_verify_util.cpp),
    // SysEvent(jsonStr) 构造只解析 header 不含 tag, 需模拟该步骤否则 tag 规则不匹配
    event->SetTag("MYTAG");
    svc.OnSysEvent(event); // 不崩溃即通过; 死链 callback 推送失败后被移除

    // 匹配过的 listener 已被 RemoveDeadListener 清理: Remove 返回不存在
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
    // null 事件直接返回
    std::shared_ptr<SysEvent> nullEvent = nullptr;
    svc.OnSysEvent(nullEvent);

    SvcIdentity callback = MakeCallback(400); // 400: test handle
    // 全字不匹配(domain 不同) + 事件类型不匹配
    std::vector<SysEventRule> rules = { MakeRule("OTHER", "EVT", "", RuleType::WHOLE_WORD, 1) };
    ASSERT_TRUE(WriteAddListenerReq(req, reqBuffer, sizeof(reqBuffer), rules, callback));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_ADD_LISTENER, nullptr, &req, &reply), IPC_CALL_SUCCEED);

    // 事件 domain/type 均不匹配: 不通知, listener 保留
    auto event = MakeEvent("DEMO", "FOO", "", 2); // 2: 事件类型与规则(1)不匹配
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
    // 超长正则(>32)与非法正则: IsMatchedWithRegex 直接返回 false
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
    svc.OnSysEvent(event); // 全部规则不匹配, 不通知, listener 保留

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
    // 空 parcel: 全0 buffer 被当合法数据, arg/rules 读取成功(全0), callback 读取失败
    IpcIoInit(&req, reqBuffer, sizeof(reqBuffer), 0);
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_LISTENER_NOT_EXIST);

    // 查询规则数超上限(100)
    QueryArgument arg;
    std::vector<SysEventQueryRule> rules(101, MakeQueryRule("DEMO")); // 101: over limit
    ASSERT_TRUE(WriteQueryReq(req, reqBuffer, sizeof(reqBuffer), arg, rules, MakeCallback(1)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_TOO_MANY_QUERY_RULES);

    // 无效 callback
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
    // maxEvents=0: ExecuteQueryRules 直接返回(不查库)
    QueryArgument arg;
    arg.maxEvents = 0;
    std::vector<SysEventQueryRule> rules = { MakeQueryRule("DEMO") };
    ASSERT_TRUE(WriteQueryReq(req, reqBuffer, sizeof(reqBuffer), arg, rules, MakeCallback(600)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    // 查询结果回推(callback 不可达) -> ERR_CAN_NOT_SEND_REQ
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_CAN_NOT_SEND_REQ);

    // 空规则(裸查询: 合成通配规则) + 时间区间 + 正常 maxEvents
    QueryArgument arg2;
    arg2.maxEvents = 10; // 10: test max events
    arg2.beginTime = 100; // 100: test begin time
    arg2.endTime = 200; // 200: test end time
    std::vector<SysEventQueryRule> emptyRules;
    ASSERT_TRUE(WriteQueryReq(req, reqBuffer, sizeof(reqBuffer), arg2, emptyRules, MakeCallback(601)));
    IpcIoInit(&reply, replyBuffer, sizeof(replyBuffer), 0);
    ASSERT_EQ(svc.Invoke(FUNC_QUERY, nullptr, &req, &reply), ERR_CAN_NOT_SEND_REQ);
}
