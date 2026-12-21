/*
 * Copyright (c) 2022-2026 Huawei Device Co., Ltd.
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
#include "event_server_test.h"

#include <cstring>

#include "event_server.h"
#include "platform_monitor.h"
#include "pipeline.h"
#include "file_util.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

void EventServerTest::SetUp()
{
    printf("EventServerTest SetUp\n");
    platform.GetPluginMap();
}

void EventServerTest::TearDown()
{
    printf("EventServerTest TearDown\n");
}

/**
 * @tc.name: PlatformMonitorTest001
 * @tc.desc: Test public interfaces of PlatformMonitor
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, PlatformMonitorTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. collect cost time of a null event and a valid event.
     * @tc.steps: step2. trigger the break interface.
     * @tc.expected: all collection and break branches run without crash.
     */
    // covered chain functions: CollectCostTime, Breaking
    PlatformMonitor monitor;
    monitor.CollectCostTime(nullptr);

    auto event = std::make_shared<PipelineEvent>("EventServerTest", nullptr);
    monitor.CollectCostTime(event.get());

    monitor.Breaking();
    // SUCCEED if all monitor branches run without crash
    SUCCEED();
}
/**
 * @tc.name: SocketDeviceApiTest001
 * @tc.desc: Test Open/ReceiveMsg/IsValidMsg/GetEvents/Close of SocketDevice
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, SocketDeviceApiTest001, TestSize.Level3)
{
    auto dev = std::make_shared<SocketDevice>("hiview_covtest_socket", 5);
    ASSERT_EQ(dev->GetEvents(), 1u); // EPOLLIN
    // open + close lifecycle
    int ret = dev->Open();
    if (ret == 0) {
        std::vector<std::shared_ptr<EventReceiver>> receivers;
        dev->ReceiveMsg(receivers); // no message, covers read branch
        ASSERT_EQ(dev->Close(), 0);
    }
    // double close / un-opened close branch
    (void)dev->Close();
    // invalid message branches
    char msg[] = "hello";
    ASSERT_FALSE(dev->IsValidMsg(nullptr, 10));
    ASSERT_FALSE(dev->IsValidMsg(msg, 0));
    ASSERT_FALSE(dev->IsValidMsg(msg, -1));
    char rawBuf[64];
    int32_t rawLen = static_cast<int32_t>(sizeof(rawBuf));
    memcpy(rawBuf, &rawLen, sizeof(rawLen));
    memset(rawBuf + sizeof(rawLen), 'x', sizeof(rawBuf) - sizeof(rawLen));
    ASSERT_FALSE(dev->IsValidMsg(rawBuf, sizeof(rawBuf) - 1)); // dataByteCnt(64) != len(63)
}

/**
 * @tc.name: PlatformMonitorApiTest001
 * @tc.desc: Test public stat/report interfaces of PlatformMonitor
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, PlatformMonitorApiTest001, TestSize.Level3)
{
    PlatformMonitor monitor;
    monitor.CollectCostTime(nullptr);
    monitor.Breaking();
    monitor.StartMonitor(std::make_shared<EventLoop>("pmTestLoop"));
    SUCCEED();
}
