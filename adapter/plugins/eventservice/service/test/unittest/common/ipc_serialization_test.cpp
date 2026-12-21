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
#include "ipc_serialization_test.h"

#include "query_argument.h"
#include "sys_event.h"
#include "sys_event_service_adapter.h"
#include "sys_event_query_rule.h"
#include "sys_event_rule.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
constexpr size_t IO_BUFFER_SIZE = 512;
}

void IpcSerializationTest::SetUpTestCase()
{
}

void IpcSerializationTest::TearDownTestCase()
{
}

void IpcSerializationTest::SetUp()
{
}

void IpcSerializationTest::TearDown()
{
}

/**
 * @tc.name: QueryArgumentMarshallTest001
 * @tc.desc: Test QueryArgument marshalling and unmarshalling round trip
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, QueryArgumentMarshallTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. marshal a query argument into an IpcIo buffer.
     * @tc.steps: step2. unmarshal it into a new argument.
     * @tc.expected: all five fields round trip without loss.
     */
    QueryArgument src;
    src.beginTime = 100; // 100: test begin time
    src.endTime = 200; // 200: test end time
    src.maxEvents = 300; // 300: test max events
    src.fromSeq = 400; // 400: test from seq
    src.toSeq = 500; // 500: test to seq

    IpcIo io;
    uint8_t buffer[IO_BUFFER_SIZE] = {0};
    IpcIoInit(&io, buffer, sizeof(buffer), 0);
    ASSERT_TRUE(src.Marshalling(io));

    // lite IpcIo shares one cursor for write and read: re-init a read io over the written region
    IpcIo readIo;
    IpcIoInit(&readIo, buffer, io.bufferCur - io.bufferBase, 0);
    QueryArgument des;
    ASSERT_TRUE(QueryArgument::Unmarshalling(readIo, des));
    ASSERT_EQ(des.beginTime, src.beginTime);
    ASSERT_EQ(des.endTime, src.endTime);
    ASSERT_EQ(des.maxEvents, src.maxEvents);
    ASSERT_EQ(des.fromSeq, src.fromSeq);
    ASSERT_EQ(des.toSeq, src.toSeq);
}

/**
 * @tc.name: QueryArgumentMarshallTest002
 * @tc.desc: Test QueryArgument marshalling with a too small buffer
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, QueryArgumentMarshallTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. marshal into a buffer which is too small.
     * @tc.expected: marshalling fails on the out of space branch.
     */
    QueryArgument src;
    IpcIo io;
    uint8_t buffer[4] = {0}; // 4 bytes: cannot hold five fields
    IpcIoInit(&io, buffer, sizeof(buffer), 0);
    ASSERT_FALSE(src.Marshalling(io));
}

/**
 * @tc.name: SysEventQueryRuleMarshallTest001
 * @tc.desc: Test SysEventQueryRule marshalling and unmarshalling round trip
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, SysEventQueryRuleMarshallTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. marshal a rule with a multi element event list.
     * @tc.steps: step2. unmarshal it into a new rule.
     * @tc.expected: domain, list, type and condition round trip.
     */
    SysEventQueryRule src;
    src.domain = "DEMO_DOMAIN";
    src.eventList = {"EVENT_A", "EVENT_B", "EVENT_C"};
    src.ruleType = 1; // 1: PREFIX rule type
    src.eventType = 2; // 2: SECURITY event type
    src.condition = "extra_condition";

    IpcIo io;
    uint8_t buffer[IO_BUFFER_SIZE] = {0};
    IpcIoInit(&io, buffer, sizeof(buffer), 0);
    ASSERT_TRUE(src.Marshalling(io));

    // lite IpcIo shares one cursor for write and read: re-init a read io over the written region
    IpcIo readIo;
    IpcIoInit(&readIo, buffer, io.bufferCur - io.bufferBase, 0);
    SysEventQueryRule des;
    ASSERT_TRUE(SysEventQueryRule::Unmarshalling(readIo, des));
    ASSERT_EQ(des.domain, src.domain);
    ASSERT_EQ(des.eventList.size(), 3); // 3 events in the list
    ASSERT_EQ(des.eventList[0], "EVENT_A"); // index 0: first event
    ASSERT_EQ(des.eventList[1], "EVENT_B"); // index 1: second event
    ASSERT_EQ(des.eventList[2], "EVENT_C"); // index 2: third event
    ASSERT_EQ(des.ruleType, src.ruleType);
    ASSERT_EQ(des.eventType, src.eventType);
    ASSERT_EQ(des.condition, src.condition);
}

/**
 * @tc.name: SysEventQueryRuleMarshallTest002
 * @tc.desc: Test SysEventQueryRule marshalling with empty fields and small buffer
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, SysEventQueryRuleMarshallTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. marshal a rule with empty domain and empty event list.
     * @tc.steps: step2. marshal into a too small buffer.
     * @tc.expected: empty values round trip, small buffer fails.
     */
    SysEventQueryRule src;
    src.domain = "";
    src.eventList = {};
    IpcIo io;
    uint8_t buffer[IO_BUFFER_SIZE] = {0};
    IpcIoInit(&io, buffer, sizeof(buffer), 0);
    ASSERT_TRUE(src.Marshalling(io));

    // lite IpcIo shares one cursor for write and read: re-init a read io over the written region
    IpcIo readIo;
    IpcIoInit(&readIo, buffer, io.bufferCur - io.bufferBase, 0);
    SysEventQueryRule des;
    ASSERT_TRUE(SysEventQueryRule::Unmarshalling(readIo, des));
    ASSERT_TRUE(des.domain.empty());
    ASSERT_TRUE(des.eventList.empty());

    IpcIo smallIo;
    uint8_t smallBuffer[4] = {0}; // 4 bytes: too small
    IpcIoInit(&smallIo, smallBuffer, sizeof(smallBuffer), 0);
    ASSERT_FALSE(src.Marshalling(smallIo));
}

/**
 * @tc.name: SysEventRuleMarshallTest001
 * @tc.desc: Test SysEventRule marshalling and unmarshalling round trip
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, SysEventRuleMarshallTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. marshal a listener rule with all fields set.
     * @tc.steps: step2. unmarshal it into a new rule.
     * @tc.expected: domain, event name, tag and types round trip.
     */
    SysEventRule src;
    src.domain = "DEMO_DOMAIN";
    src.eventName = "DEMO_EVENT";
    src.tag = "DEMO_TAG";
    src.ruleType = 2; // 2: REGULAR rule type
    src.eventType = 4; // 4: BEHAVIOR event type

    IpcIo io;
    uint8_t buffer[IO_BUFFER_SIZE] = {0};
    IpcIoInit(&io, buffer, sizeof(buffer), 0);
    ASSERT_TRUE(src.Marshalling(io));

    // lite IpcIo shares one cursor for write and read: re-init a read io over the written region
    IpcIo readIo;
    IpcIoInit(&readIo, buffer, io.bufferCur - io.bufferBase, 0);
    SysEventRule des;
    ASSERT_TRUE(SysEventRule::Unmarshalling(readIo, des));
    ASSERT_EQ(des.domain, src.domain);
    ASSERT_EQ(des.eventName, src.eventName);
    ASSERT_EQ(des.tag, src.tag);
    ASSERT_EQ(des.ruleType, src.ruleType);
    ASSERT_EQ(des.eventType, src.eventType);
}

/**
 * @tc.name: SysEventRuleMarshallTest002
 * @tc.desc: Test SysEventRule marshalling with a too small buffer
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, SysEventRuleMarshallTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. marshal into a buffer which is too small.
     * @tc.expected: marshalling fails on the out of space branch.
     */
    SysEventRule src;
    src.domain = "DEMO";
    IpcIo io;
    uint8_t buffer[4] = {0}; // 4 bytes: cannot hold the domain
    IpcIoInit(&io, buffer, sizeof(buffer), 0);
    ASSERT_FALSE(src.Marshalling(io));
}

/**
 * @tc.name: SysEventServiceAdapterTest001
 * @tc.desc: Test OnSysEvent of SysEventServiceAdapter with null input
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, SysEventServiceAdapterTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. send a null event to the adapter.
     * @tc.expected: null input is rejected by the guard branch without crash.
     */
    // covered functions: OnSysEvent
    std::shared_ptr<SysEvent> nullEvent = nullptr;
    SysEventServiceAdapter::OnSysEvent(nullEvent);
    SUCCEED();
}

/**
 * @tc.name: SvcIdentityRoundTripTest001
 * @tc.desc: Test SvcIdentity write/read round trip via WriteRemoteObject/ReadRemoteObject
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, SvcIdentityRoundTripTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. write a binder type SvcIdentity (handle <= 0) into an IpcIo buffer.
     * @tc.steps: step2. rewind the shared cursor and read it back.
     * @tc.expected: cookie round trips without loss and handle becomes invalid, without
     *               touching the rpc session (handle > 0 path would call WaitForProxyInit,
     *               which requires a live ipc session and is not offline testable).
     */
    IpcIo io;
    uint8_t buffer[256] = {0}; // 256: test buffer size
    IpcIoInit(&io, buffer, sizeof(buffer), 8); // 8: max binder objects
    SvcIdentity src;
    src.handle = 0; // 0: binder object path (handle <= 0)
    src.token = 0;
    src.cookie = 100; // 100: test cookie
    ASSERT_TRUE(WriteRemoteObject(&io, &src));
    io.bufferCur = io.bufferBase;
    SvcIdentity dst;
    dst.handle = 0;
    dst.token = 0;
    dst.cookie = 0;
    ASSERT_TRUE(ReadRemoteObject(&io, &dst));
    ASSERT_EQ(static_cast<uintptr_t>(dst.cookie), static_cast<uintptr_t>(100)); // 100: test cookie
    ASSERT_EQ(dst.handle, static_cast<uint32_t>(IPC_INVALID_HANDLE));
}

/**
 * @tc.name: SvcIdentityRoundTripTest002
 * @tc.desc: Test ReadRemoteObject on an empty io (no write before read)
 * @tc.type: FUNC
 */
HWTEST_F(IpcSerializationTest, SvcIdentityRoundTripTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: read a remote object from a freshly initialized (all zero) io.
     * @tc.expected: the zeroed flat object is read back as a handle type object with
     *               handle 0, without crash (offsets area matches the cursor offset 0).
     */
    IpcIo io;
    uint8_t buffer[256] = {0}; // 256: test buffer size
    IpcIoInit(&io, buffer, sizeof(buffer), 8); // 8: max binder objects
    SvcIdentity dst;
    dst.handle = 0;
    dst.token = 0;
    dst.cookie = 0;
    bool ok = ReadRemoteObject(&io, &dst);
    ASSERT_TRUE(ok);
    ASSERT_EQ(dst.handle, 0); // 0: zeroed object read back
}
