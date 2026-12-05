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
