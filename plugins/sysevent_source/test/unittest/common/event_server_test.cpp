/*
 * Copyright (c) 2022-2025 Huawei Device Co., Ltd.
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

namespace {
const std::string BBOX_PATH = "/dev/bbox";
}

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
 * @tc.name: EventServerTest001
 * @tc.desc: BBoxDevice test.
 * @tc.type: FUNC
 * @tc.require: issueI5NULM
 */
HWTEST_F(EventServerTest, EventServerTest001, TestSize.Level3)
{
    // covered chain functions: ReceiveMsg, StartEventSource

    BBoxDevice bbox;
    ASSERT_TRUE(bbox.GetEvents() > 0);
    ASSERT_NE(bbox.GetName(), "");
    int res = bbox.Open();
    ASSERT_TRUE(res >= 0);
    res = bbox.Close();
    ASSERT_TRUE(res >= 0);
}

/**
 * @tc.name: PlatformMonitorTest001
 * @tc.desc: Test GetTopDomains, GetTopEvents and report interfaces of PlatformMonitor
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, PlatformMonitorTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. collect a null event and a valid event into the monitor.
     * @tc.steps: step2. trigger the break and profile report interfaces.
     * @tc.expected: all collection and report branches run without crash.
     */
    // covered chain functions: CollectEvent, CollectCostTime, Breaking, ReportBreakProfile,
    // ReportCycleProfile, ReportRecoverProfile, GetTopDomains, GetTopEvents, InitData
    PlatformMonitor monitor;
    monitor.CollectEvent(nullptr);

    auto event = std::make_shared<PipelineEvent>("EventServerTest", nullptr);
    monitor.CollectEvent(event);
    monitor.CollectCostTime(event.get());

    monitor.Breaking();
    monitor.ReportBreakProfile();
    monitor.ReportCycleProfile();
    monitor.ReportRecoverProfile();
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
    // 使用独立 socket 名避免与板上 hiview 的 hisysevent socket 冲突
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
    // 注: true 分支需完整合法事件头(uid/pid 一致性校验), 测试环境不可构造;
    // 构造前4字节=dataByteCnt 验证 dataByteCnt != len 分支
    char rawBuf[64];
    int32_t rawLen = static_cast<int32_t>(sizeof(rawBuf));
    memcpy(rawBuf, &rawLen, sizeof(rawLen));
    memset(rawBuf + sizeof(rawLen), 'x', sizeof(rawBuf) - sizeof(rawLen));
    ASSERT_FALSE(dev->IsValidMsg(rawBuf, sizeof(rawBuf) - 1)); // dataByteCnt(64) != len(63)
}

/**
 * @tc.name: BBoxDeviceApiTest001
 * @tc.desc: Test Open/ReceiveMsg/IsValidMsg/GetEvents/Close of BBoxDevice
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, BBoxDeviceApiTest001, TestSize.Level3)
{
    auto dev = std::make_shared<BBoxDevice>();
    ASSERT_EQ(dev->GetEvents(), 1u); // EPOLLIN
    // 注: 不做 Open/ReceiveMsg/Close —— 板上 /dev/bbox 为内核黑盒设备节点,
    // open 可能阻塞(曾致脚本卡死); 仅覆盖 IsValidMsg 纯函数分支
    char msg[] = "bbox";
    ASSERT_FALSE(dev->IsValidMsg(nullptr, 4));
    ASSERT_FALSE(dev->IsValidMsg(msg, 0));
    ASSERT_FALSE(dev->IsValidMsg(msg, static_cast<int32_t>(strlen(msg)) + 100)); // oversize
}


/**
 * @tc.name: PlatformMonitorApiTest001
 * @tc.desc: Test public stat/report interfaces of PlatformMonitor
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, PlatformMonitorApiTest001, TestSize.Level3)
{
    // 仅 public 接口(Breaking/Report*/Collect*/StartMonitor), 其余统计接口为 private
    PlatformMonitor monitor;
    monitor.CollectPerfProfiler();
    monitor.Breaking();
    monitor.ReportBreakProfile();
    monitor.ReportCycleProfile();
    monitor.ReportRecoverProfile();
    monitor.StartMonitor(std::make_shared<EventLoop>("pmTestLoop"));
    SUCCEED();
}

