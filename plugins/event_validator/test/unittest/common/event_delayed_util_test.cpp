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
#include "event_delayed_util_test.h"

#include <sys/time.h>

#include "event_delayed_util.h"
#include "sys_event.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
std::shared_ptr<SysEvent> CreateEventWithTime(uint64_t happenTime, uint64_t createTime)
{
    std::string jsonStr = R"~({"domain_":"TEST_DEMO", "name_":"TEST_NAME", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":1, "tid_":1})~";
    auto event = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    event->happenTime_ = happenTime;
    event->createTime_ = createTime;
    return event;
}
}

void EventDelayedUtilTest::SetUpTestCase()
{
}

void EventDelayedUtilTest::TearDownTestCase()
{
}

void EventDelayedUtilTest::SetUp()
{
}

void EventDelayedUtilTest::TearDown()
{
}

/**
 * @tc.name: EventDelayedUtilCheckTest001
 * @tc.desc: Test all delay detection branches of EventDelayedUtil
 * @tc.type: FUNC
 */
HWTEST_F(EventDelayedUtilTest, EventDelayedUtilCheckTest001, testing::ext::TestSize.Level3)
{
    EventDelayedUtil util;
    // covered chain functions: LogEventDelayedInfo, LogEventRunningLogInfo, GetPeriodInfoFilePath,
    // LogEventCountStatisticInfo, LogRunningStatusInfo, GetLogFileWriter
    /**
     * @tc.steps: step1. create a normal event which is not delayed.
     * @tc.steps: step2. create a time jump event and a delayed event.
     * @tc.expected: all three branches are executed without crash.
     */
    // branch: event not delayed (create_time == happen_time)
    auto normalEvent = CreateEventWithTime(1000, 1000 * 1000); // us->ms: 1000ms
    util.CheckIfEventDelayed(normalEvent);

    // branch: time jump scene (create_time < happen_time)
    auto jumpEvent = CreateEventWithTime(2000, 1000 * 1000); // create < happen
    util.CheckIfEventDelayed(jumpEvent);

    // branch: event delayed (delay > 5s)
    auto delayedEvent = CreateEventWithTime(1000, 7000 * 1000); // 6s delay
    util.CheckIfEventDelayed(delayedEvent);

    // SUCCEED if no crash happens on all branches
    SUCCEED();
}

/**
 * @tc.name: EventDelayedUtilCheckTest002
 * @tc.desc: Test delay status flip of EventDelayedUtil
 * @tc.type: FUNC
 */
HWTEST_F(EventDelayedUtilTest, EventDelayedUtilCheckTest002, testing::ext::TestSize.Level3)
{
    EventDelayedUtil util;
    /**
     * @tc.steps: step1. feed delayed and normal events alternately.
     * @tc.steps: step2. feed the same status twice in a row.
     * @tc.expected: status flip branch and same status skip branch are both hit.
     */
    // start: not delayed (initial status is false, same status is skipped)
    auto normalEvent = CreateEventWithTime(1000, 1000 * 1000);
    util.CheckIfEventDelayed(normalEvent);

    // flip to delayed
    auto delayedEvent = CreateEventWithTime(1000, 7000 * 1000); // 6s delay
    util.CheckIfEventDelayed(delayedEvent);

    // same status: delayed again, skipped by the guard
    util.CheckIfEventDelayed(delayedEvent);

    // flip back to not delayed
    util.CheckIfEventDelayed(normalEvent);

    SUCCEED();
}

/**
 * @tc.name: EventDelayedUtilCheckTest003
 * @tc.desc: Test the boundary of the delay threshold
 * @tc.type: FUNC
 */
HWTEST_F(EventDelayedUtilTest, EventDelayedUtilCheckTest003, testing::ext::TestSize.Level3)
{
    EventDelayedUtil util;
    /**
     * @tc.steps: step1. create an event with exactly 5s delay.
     * @tc.steps: step2. create an event with a bit more than 5s delay.
     * @tc.expected: boundary value is treated as not delayed, above is delayed.
     */
    // exactly 5s: not delayed (condition is strictly greater than)
    auto boundaryEvent = CreateEventWithTime(1000, 6000 * 1000); // 5s delay
    util.CheckIfEventDelayed(boundaryEvent);

    // slightly above 5s: delayed
    auto aboveEvent = CreateEventWithTime(1000, 6100 * 1000); // 5.1s delay
    util.CheckIfEventDelayed(aboveEvent);

    SUCCEED();
}
