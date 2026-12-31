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
#include "logger_event_test.h"

#include <cstdint>
#include <string>
#include <vector>

#include "logger_event.h"
#include "param_value.h"
#include "plugin_stats_event.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
class TestLoggerEvent : public LoggerEvent {
public:
    TestLoggerEvent(const std::string& name, HiSysEvent::EventType type)
        : LoggerEvent(name, type) {}
    ~TestLoggerEvent() {}
    void Report() {}
    void InitParam(const std::string& name, const ParamValue& value)
    {
        paramMap_[name] = value;
    }
};
}

void LoggerEventTest::SetUpTestCase()
{
}

void LoggerEventTest::TearDownTestCase()
{
}

void LoggerEventTest::SetUp()
{
}

void LoggerEventTest::TearDown()
{
}

/**
 * @tc.name: LoggerEventJsonTest001
 * @tc.desc: Test LoggerEvent ToJsonString with all supported param types
 * @tc.type: FUNC
 */
HWTEST_F(LoggerEventTest, LoggerEventJsonTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. init params of seven types in a logger event.
     * @tc.steps: step2. serialize the event to a json string.
     * @tc.expected: json string contains domain, name, type and all param values.
     */
    // covered chain functions: ToJsonString, GetValue
    TestLoggerEvent event("PLUGIN_STATISTIC", HiSysEvent::EventType::STATISTIC);
    event.InitParam("u8", ParamValue(static_cast<uint8_t>(8)));
    event.InitParam("u16", ParamValue(static_cast<uint16_t>(16)));
    event.InitParam("u32", ParamValue(static_cast<uint32_t>(32)));
    event.InitParam("u64", ParamValue(static_cast<uint64_t>(64)));
    event.InitParam("str", ParamValue(std::string("value")));
    event.InitParam("u32vec", ParamValue(std::vector<uint32_t>({1, 2, 3})));
    event.InitParam("strvec", ParamValue(std::vector<std::string>({"a", "b"})));

    std::string jsonStr = event.ToJsonString();
    ASSERT_TRUE(jsonStr.find("PLUGIN_STATISTIC") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("\"u32\":32") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("\"u64\":64") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("\"str\":\"value\"") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("\"u32vec\":[1,2,3]") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("\"strvec\":[\"a\",\"b\"]") != std::string::npos);
    ASSERT_EQ(event.GetValue("u16").GetUint16(), 16U);
}

/**
 * @tc.name: LoggerEventUpdateTest001
 * @tc.desc: Test LoggerEvent InnerUpdate branches with same type, diff type and new name
 * @tc.type: FUNC
 */
HWTEST_F(LoggerEventTest, LoggerEventUpdateTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. init a uint32 param and update it with a same type value.
     * @tc.steps: step2. update it with a string value and a new name.
     * @tc.expected: same type update takes effect, others keep the origin value.
     */
    // covered chain functions: InnerUpdate, ToJsonString, GetValue
    TestLoggerEvent event("PLUGIN_LOAD", HiSysEvent::EventType::FAULT);
    event.InitParam("count", ParamValue(static_cast<uint32_t>(1)));

    event.Update<uint32_t>("count", 5);
    ASSERT_EQ(event.GetValue("count").GetUint32(), 5U);

    event.Update<std::string>("count", std::string("text"));
    ASSERT_EQ(event.GetValue("count").GetUint32(), 5U);

    event.Update<uint32_t>("new_name", 9);
    std::string jsonStr = event.ToJsonString();
    ASSERT_TRUE(jsonStr.find("\"count\":5") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("new_name") == std::string::npos);
}

/**
 * @tc.name: PluginStatsEventUpdateTest001
 * @tc.desc: Test PluginStatsEvent InnerUpdate with proc time statistics chain
 * @tc.type: FUNC
 */
HWTEST_F(LoggerEventTest, PluginStatsEventUpdateTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. update proc name and proc time of a stats event.
     * @tc.steps: step2. update with a smaller proc time to hit the early return branch.
     * @tc.expected: total, total time and average time are updated, top k keeps the max value.
     */
    // covered chain functions: InnerUpdate, UpdateTotalNum, UpdateTotalTime, UpdateAvgTime, UpdateTopK
    PluginStatsEvent event("PLUGIN_STATS", HiSysEvent::EventType::STATISTIC);
    event.Update<std::string>("PROC_NAME", std::string("plugin_x"));
    event.Update<uint32_t>("PROC_TIME", 5);
    ASSERT_EQ(event.GetValue("TOTAL").GetUint32(), 1U);
    ASSERT_EQ(event.GetValue("TOTAL_TIME").GetUint64(), 5U);
    ASSERT_EQ(event.GetValue("AVG_TIME").GetUint32(), 5U);

    event.Update<uint32_t>("PROC_TIME", 1);
    event.Update<uint32_t>("PROC_TIME", 0);
    ASSERT_EQ(event.GetValue("TOTAL").GetUint32(), 3U);
    ASSERT_EQ(event.GetValue("TOTAL_TIME").GetUint64(), 6U);
    ASSERT_EQ(event.GetValue("AVG_TIME").GetUint32(), 2U);
    ASSERT_EQ(event.GetValue("PROC_TIME").GetUint32(), 0U);
    auto topKTime = event.GetValue("TOP_K_TIME").GetUint32Vec();
    ASSERT_EQ(topKTime.front(), 5U);
    ASSERT_EQ(topKTime[1], 1U);
    auto topKEvent = event.GetValue("TOP_K_EVENT").GetStringVec();
    ASSERT_EQ(topKEvent.front(), std::string("plugin_x"));
}
