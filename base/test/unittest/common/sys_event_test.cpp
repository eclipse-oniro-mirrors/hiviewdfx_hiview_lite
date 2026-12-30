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
#include "sys_event_test.h"

#include <ctime>
#include <iostream>
#include <limits>
#include <memory>
#include <regex>
#include <vector>

#include "sys_event.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
constexpr int SCALE_FACTOR = 2;
const std::vector<int64_t> ORIGIN_INT_VEC = {1, 2, 3};
const std::vector<uint64_t> ORIGIN_UINT_VEC = {1, 2, 3};
const std::vector<double> ORIGIN_INT_TO_DOUBLE_VEC = {1.0, 2.0, 3.0};
const std::vector<double> ORIGIN_DOUBLE_VEC = {1.0, 2.2, 4.8};
const std::vector<int64_t> ORIGIN_DOUBLE_TO_INT_VEC = {1, 2, 4};
const std::vector<uint64_t> ORIGIN_DOUBLE_TO_UINT_VEC = {1, 2, 4};

template<typename T>
std::string TransNumberVecToStr(const std::vector<T>& nums)
{
    std::string jsonStr = "[";
    if (nums.empty()) {
        jsonStr.append("]");
        return jsonStr;
    }
    for (auto num : nums) {
        jsonStr.append(std::to_string(num));
        jsonStr.append(", ");
    }
    jsonStr.erase(jsonStr.length() - 1);
    jsonStr.append("]");
    return jsonStr;
}

std::string GetOriginTestString()
{
    std::string jsonStr = R"~({"domain_":"DEMO", "name_":"NAME1", "type_":1, "tz_":"+0800", "time_":1620271291188,
        "pid_":6527, "tid_":6527, "traceid_":"f0ed6160bb2df4b", "spanid_":"10", "pspanid_":"20", "trace_flag_":4,)~";
    jsonStr.append(R"~("EMPTY_ARRAY":[], "INT_ARRAY1":[)~");
    jsonStr.append(std::to_string(std::numeric_limits<int64_t>::min()));
    jsonStr.append(R"~(,)~");
    jsonStr.append(std::to_string(std::numeric_limits<int64_t>::max()));
    jsonStr.append(R"~(], "INT_ARRAY2":)~");
    jsonStr.append(TransNumberVecToStr(ORIGIN_INT_VEC));
    jsonStr.append(R"~(, "UINT_ARRAY1":[)~");
    jsonStr.append(std::to_string(std::numeric_limits<uint64_t>::min()));
    jsonStr.append(R"~(,)~");
    jsonStr.append(std::to_string(std::numeric_limits<uint64_t>::max()));
    jsonStr.append(R"~(], "UINT_ARRAY2":)~");
    jsonStr.append(TransNumberVecToStr(ORIGIN_UINT_VEC));
    jsonStr.append(R"~(, "FLOAT_ARRAY1":[)~");
    jsonStr.append(std::to_string((static_cast<double>(std::numeric_limits<int64_t>::min()) * SCALE_FACTOR)));
    jsonStr.append(R"~(,)~");
    jsonStr.append(std::to_string((static_cast<double>(std::numeric_limits<uint64_t>::max()) * SCALE_FACTOR)));
    jsonStr.append(R"~(], "FLOAT_ARRAY2":)~");
    jsonStr.append(TransNumberVecToStr(ORIGIN_DOUBLE_VEC));
    jsonStr.append(R"~(, "STR_ARRAY":["STR1", "STR2", "STR3"]})~");
    return jsonStr;
}
}
void SysEventTest::SetUpTestCase()
{
}

void SysEventTest::TearDownTestCase()
{
}

void SysEventTest::SetUp()
{
}

void SysEventTest::TearDown()
{
}

/**
 * @tc.name: TestSendBaseType001
 * @tc.desc: create base sys event
 * @tc.type: FUNC
 * @tc.require: AR000FT2Q2 AR000FT2Q3
 */
HWTEST_F(SysEventTest, TestSendBaseType001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::cout << "TestSendBaseType001 test base type" << std::endl;
    SysEventCreator sysEventCreator("DEMO", "EVENT_NAME", SysEventCreator::FAULT);
    sysEventCreator.SetKeyValue("KEY", 1);
    std::shared_ptr<SysEvent> sysEvent = std::make_shared<SysEvent>("test", nullptr, sysEventCreator);
    std::regex expValue(R"~(\{"domain_":"DEMO","name_":"EVENT_NAME","type_":1,"time_":\d+,"tz_":"[\+\-]\d+",)~"
        R"~("pid_":\d+,"tid_":\d+,"uid_":\d+,"log_":0,"id_":"\d+","KEY":1\})~");
    std::cout << "size=" << sysEvent->AsJsonStr().size() << ", jsonStr:" << sysEvent->AsJsonStr() << std::endl;
    std::smatch baseMatch;
    auto eventJsonStr = sysEvent->AsJsonStr();
    bool isMatch = std::regex_match(eventJsonStr, baseMatch, expValue);
    ASSERT_TRUE(isMatch);
}

/**
 * @tc.name: TestSendIntVectorType002
 * @tc.desc: create base sys event
 * @tc.type: FUNC
 * @tc.require: AR000FT2Q2 AR000FT2Q3
 */
HWTEST_F(SysEventTest, TestSendIntVectorType002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::cout << "TestSendIntVectorType002 test vector<int> type" << std::endl;
    SysEventCreator sysEventCreator("DEMO", "EVENT_NAME", SysEventCreator::FAULT);
    std::vector<int> values = {1, 2, 3};
    sysEventCreator.SetKeyValue("KEY", values);
    std::shared_ptr<SysEvent> sysEvent = std::make_shared<SysEvent>("test", nullptr, sysEventCreator);
    std::regex expValue(R"~(\{"domain_":"DEMO","name_":"EVENT_NAME","type_":1,"time_":\d+,"tz_":"[\+\-]\d+",)~"
        R"~("pid_":\d+,"tid_":\d+,"uid_":\d+,"log_":0,"id_":"\d+","KEY":\[1,2,3\]\})~");
    std::cout << "size=" << sysEvent->AsJsonStr().size() << ", jsonStr:" << sysEvent->AsJsonStr() << std::endl;
    std::smatch baseMatch;
    auto eventJsonStr = sysEvent->AsJsonStr();
    bool isMatch = std::regex_match(eventJsonStr, baseMatch, expValue);
    ASSERT_TRUE(isMatch);
}

/**
 * @tc.name: TestSysEventValueParse001
 * @tc.desc: Parse customized value as int64_t type from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::string jsonStr = R"~({"domain_":"DEMO", "name_":"VALUE_PARSE001", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":6527, "tid_":6527, "traceid_":"f0ed5160bb2df4b",
        "spanid_":"10", "pspanid_":"20", "trace_flag_":4,)~";
    jsonStr.append(R"~("INT_VAL1":-1, "INT_VAL2":1, "INT_VAL3":)~");
    jsonStr.append(std::to_string(std::numeric_limits<int64_t>::min()));
    jsonStr.append(R"~(, "INT_VAL4":)~");
    jsonStr.append(std::to_string(std::numeric_limits<int64_t>::max()));
    jsonStr.append(R"~(, "UINT_VAL1":10, "UINT_VAL2":1000, "UINT_VAL3":)~");
    jsonStr.append(std::to_string(std::numeric_limits<uint64_t>::min()));
    jsonStr.append(R"~(, "UINT_VAL4":)~");
    jsonStr.append(std::to_string(std::numeric_limits<uint64_t>::max()));
    jsonStr.append("}");

    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent != nullptr);
    int64_t dest = sysEvent->GetEventIntValue("INT_VAL1");
    ASSERT_EQ(dest, -1); // test value
    dest = sysEvent->GetEventIntValue("INT_VAL2");
    ASSERT_EQ(dest, 1); // test value
    dest = sysEvent->GetEventIntValue("INT_VAL3");
    ASSERT_EQ(dest, std::numeric_limits<int64_t>::min());
    dest = sysEvent->GetEventIntValue("INT_VAL4");
    ASSERT_EQ(dest, std::numeric_limits<int64_t>::max());
    dest = sysEvent->GetEventIntValue("UINT_VAL1");
    ASSERT_EQ(dest, 10); // test value
    dest = sysEvent->GetEventIntValue("UINT_VAL2");
    ASSERT_EQ(dest, 1000); // test value
    dest = sysEvent->GetEventIntValue("UINT_VAL3");
    ASSERT_EQ(dest, static_cast<int64_t>(std::numeric_limits<uint64_t>::min()));
    dest = sysEvent->GetEventIntValue("UINT_VAL4");
    ASSERT_EQ(dest, 0); // test value
}

/**
 * @tc.name: TestSysEventValueParse002
 * @tc.desc: Parse customized value as uint64_t type from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::string jsonStr = R"~({"domain_":"DEMO", "name_":"VALUE_PARSE001", "type_":1, "tz_":"+0800",
        "time_":1620271291188,
        "pid_":6527, "tid_":6527, "traceid_":"f0ed5160bb2df4b", "spanid_":"10", "pspanid_":"20", "trace_flag_":4,)~";
    jsonStr.append(R"~("INT_VAL1":-1, "INT_VAL2":1, "INT_VAL3":)~");
    jsonStr.append(std::to_string(std::numeric_limits<int64_t>::min()));
    jsonStr.append(R"~(, "INT_VAL4":)~");
    jsonStr.append(std::to_string(std::numeric_limits<int64_t>::max()));
    jsonStr.append(R"~(, "UINT_VAL1":10, "UINT_VAL2":1000, "UINT_VAL3":)~");
    jsonStr.append(std::to_string(std::numeric_limits<uint64_t>::min()));
    jsonStr.append(R"~(, "UINT_VAL4":)~");
    jsonStr.append(std::to_string(std::numeric_limits<uint64_t>::max()));
    jsonStr.append("}");

    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent != nullptr);
    uint64_t dest = sysEvent->GetEventUintValue("INT_VAL1");
    ASSERT_EQ(dest, 0); // test value
    dest = sysEvent->GetEventUintValue("INT_VAL2");
    ASSERT_EQ(dest, 1); // test value
    dest = sysEvent->GetEventUintValue("INT_VAL3");
    ASSERT_EQ(dest, 0); // test value
    dest = sysEvent->GetEventUintValue("INT_VAL4");
    ASSERT_EQ(dest, static_cast<uint64_t>(std::numeric_limits<int64_t>::max()));
    dest = sysEvent->GetEventUintValue("UINT_VAL1");
    ASSERT_EQ(dest, 10); // test value
    dest = sysEvent->GetEventUintValue("UINT_VAL2");
    ASSERT_EQ(dest, 1000); // test value
    dest = sysEvent->GetEventUintValue("UINT_VAL3");
    ASSERT_EQ(dest, std::numeric_limits<uint64_t>::min());
    dest = sysEvent->GetEventUintValue("UINT_VAL4");
    ASSERT_EQ(dest, std::numeric_limits<uint64_t>::max());
}

/**
 * @tc.name: TestSysEventValueParse003
 * @tc.desc: Parse customized value as double type from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse003, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::string jsonStr = R"~({"domain_":"DEMO", "name_":"VALUE_PARSE001", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":6527, "tid_":6527, "traceid_":"f0ed5160bb2df4b", "spanid_":"10",
        "pspanid_":"20", "trace_flag_":4, "FLOAT_VAL1":-1.0, "FLOAT_VAL2":1.0})~";

    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent != nullptr);
    double dest = sysEvent->GetEventDoubleValue("FLOAT_VAL1");
    ASSERT_EQ(dest, -1); // test value
    dest = sysEvent->GetEventDoubleValue("FLOAT_VAL2");
    ASSERT_EQ(dest, 1); // test value
}

/**
 * @tc.name: TestSysEventValueParse004
 * @tc.desc: Parse base value as int64_t type from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse004, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::string jsonStr = R"~({"domain_":"DEMO", "name_":"VALUE_PARSE001", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":6527, "tid_":-6527, "traceid_":"f0ed5160bb2df4b", "spanid_":"10",
        "pspanid_":"20", "trace_flag_":4, "FLOAT_VAL1":-1.0, "FLOAT_VAL2":1.0,)~";
    jsonStr.append(R"~("FLOAT_VAL3":)~");
    jsonStr.append(std::to_string((static_cast<double>(std::numeric_limits<int64_t>::min()) * SCALE_FACTOR)));
    jsonStr.append(R"~("FLOAT_VAL4":)~");
    jsonStr.append(std::to_string((static_cast<double>(std::numeric_limits<int64_t>::max()) * SCALE_FACTOR)));
    jsonStr.append("}");

    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent != nullptr);
    int64_t dest = sysEvent->GetEventIntValue("domain_");
    ASSERT_EQ(dest, 0); // test value
    dest = sysEvent->GetEventIntValue("type_");
    ASSERT_EQ(dest, 1); // test value
    dest = sysEvent->GetEventIntValue("time_");
    ASSERT_EQ(dest, 1620271291188); // test value
    dest = sysEvent->GetEventIntValue("tz_");
    ASSERT_EQ(dest, 27); // test value
    dest = sysEvent->GetEventIntValue("pid_");
    ASSERT_EQ(dest, 6527); // test value
    dest = sysEvent->GetEventIntValue("traceid_");
    ASSERT_EQ(dest, 1085038850905136971); // test value: f0ed5160bb2df4b
    dest = sysEvent->GetEventIntValue("trace_flag_");
    ASSERT_EQ(dest, 4); // test value
    dest = sysEvent->GetEventIntValue("FLOAT_VAL1");
    ASSERT_EQ(dest, -1); // test value
    dest = sysEvent->GetEventIntValue("FLOAT_VAL2");
    ASSERT_EQ(dest, 1); // test value
    dest = sysEvent->GetEventIntValue("FLOAT_VAL3");
    ASSERT_EQ(dest, 0); // test value
    dest = sysEvent->GetEventIntValue("FLOAT_VAL4");
    ASSERT_EQ(dest, 0); // test value
}

/**
 * @tc.name: TestSysEventValueParse005
 * @tc.desc: Parse base value as uint64_t type from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse005, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::string jsonStr = R"~({"domain_":"DEMO", "name_":"VALUE_PARSE001", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":6527, "tid_":6527, "traceid_":"f0ed5160bb2df4b", "spanid_":"10",
        "pspanid_":"20", "trace_flag_":4, "FLOAT_VAL1":-1.0, "FLOAT_VAL2":1.0,)~";
    jsonStr.append(R"~("FLOAT_VAL3":)~");
    jsonStr.append(std::to_string((static_cast<double>(std::numeric_limits<uint64_t>::min()) * SCALE_FACTOR)));
    jsonStr.append(R"~("FLOAT_VAL4":)~");
    jsonStr.append(std::to_string((static_cast<double>(std::numeric_limits<uint64_t>::max()) * SCALE_FACTOR)));
    jsonStr.append("}");

    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent != nullptr);
    uint64_t dest = sysEvent->GetEventUintValue("domain_");
    ASSERT_EQ(dest, 0); // test value
    dest = sysEvent->GetEventUintValue("type_");
    ASSERT_EQ(dest, 1); // test value
    dest = sysEvent->GetEventUintValue("time_");
    ASSERT_EQ(dest, 1620271291188); // test value
    dest = sysEvent->GetEventUintValue("tz_");
    ASSERT_EQ(dest, 27); // test value
    dest = sysEvent->GetEventUintValue("pid_");
    ASSERT_EQ(dest, 6527); // test value
    dest = sysEvent->GetEventUintValue("traceid_");
    ASSERT_EQ(dest, 1085038850905136971); // test value: f0ed5160bb2df4b
    dest = sysEvent->GetEventUintValue("trace_flag_");
    ASSERT_EQ(dest, 4); // test value
    dest = sysEvent->GetEventUintValue("FLOAT_VAL1");
    ASSERT_EQ(dest, 0); // test value
    dest = sysEvent->GetEventUintValue("FLOAT_VAL2");
    ASSERT_EQ(dest, 1); // test value
    dest = sysEvent->GetEventUintValue("FLOAT_VAL3");
    ASSERT_EQ(dest, 0); // test value
    dest = sysEvent->GetEventUintValue("FLOAT_VAL4");
    ASSERT_EQ(dest, 0); // test value
}

/**
 * @tc.name: TestSysEventValueParse006
 * @tc.desc: Parse base value as double type from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse006, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::string jsonStr = R"~({"domain_":"DEMO", "name_":"VALUE_PARSE001", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":6527, "tid_":6527, "traceid_":"f0ed5160bb2df4b", "spanid_":"10",
        "pspanid_":"20", "trace_flag_":4, "FLOAT_VAL1":-1.0, "FLOAT_VAL2":1.0})~";

    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent != nullptr);
    double dest = sysEvent->GetEventDoubleValue("domain_");
    ASSERT_EQ(dest, 0.0); // test value
    dest = sysEvent->GetEventDoubleValue("type_");
    ASSERT_EQ(dest, 1); // test value
    dest = sysEvent->GetEventDoubleValue("time_");
    ASSERT_EQ(dest, 1620271291188); // test value
    dest = sysEvent->GetEventDoubleValue("tz_");
    ASSERT_EQ(dest, 27); // test value
    dest = sysEvent->GetEventDoubleValue("pid_");
    ASSERT_EQ(dest, 6527); // test value
    dest = sysEvent->GetEventDoubleValue("trace_flag_");
    ASSERT_EQ(dest, 4); // test value
    dest = sysEvent->GetEventDoubleValue("FLOAT_VAL1");
    ASSERT_EQ(dest, -1); // test value
    dest = sysEvent->GetEventDoubleValue("FLOAT_VAL2");
    ASSERT_EQ(dest, 1); // test value
}

/**
 * @tc.name: TestSysEventValueParse007
 * @tc.desc: Parse base value as string type from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse007, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create base sys event
     */
    std::string jsonStr = R"~({"domain_":"DEMO", "name_":"VALUE_PARSE001", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":6527, "tid_":6527, "traceid_":"f0ed5160bb2df4b", "spanid_":"10",
        "pspanid_":"20", "trace_flag_":4, "FLOAT_VAL1":-1.0, "FLOAT_VAL2":1.0})~";

    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent != nullptr);
    std::string dest = sysEvent->GetEventValue("domain_");
    ASSERT_EQ(dest, "DEMO"); // test value
    dest = sysEvent->GetEventValue("type_");
    ASSERT_EQ(dest, ""); // test value
    dest = sysEvent->GetEventValue("time_");
    ASSERT_EQ(dest, ""); // test value
    dest = sysEvent->GetEventValue("tz_");
    ASSERT_EQ(dest, "+0800"); // test value
    dest = sysEvent->GetEventValue("pid_");
    ASSERT_EQ(dest, ""); // test value
    dest = sysEvent->GetEventValue("traceid_");
    ASSERT_EQ(dest, "f0ed5160bb2df4b"); // test value
    dest = sysEvent->GetEventValue("trace_flag_");
    ASSERT_EQ(dest, ""); // test value
    dest = sysEvent->GetEventValue("FLOAT_VAL1");
    ASSERT_EQ(dest, ""); // test value
    dest = sysEvent->GetEventValue("FLOAT_VAL2");
    ASSERT_EQ(dest, ""); // test value
}

/**
 * @tc.name: TestSysEventValueParse008
 * @tc.desc: Parse base value as int64_t array from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse008, testing::ext::TestSize.Level3)
{
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_TRUE(sysEvent != nullptr);
    std::vector<int64_t> dest1;
    ASSERT_TRUE(sysEvent->GetEventIntArrayValue("INT_ARRAY1", dest1));
    ASSERT_EQ(dest1.size(), 2); // test value
    ASSERT_TRUE((dest1[0] == std::numeric_limits<int64_t>::min()) &&
        (dest1[1] == std::numeric_limits<int64_t>::max()));
    std::vector<int64_t> dest2;
    ASSERT_TRUE(sysEvent->GetEventIntArrayValue("INT_ARRAY2", dest2));
    ASSERT_EQ(dest2, ORIGIN_INT_VEC);
    std::vector<int64_t> dest3;
    ASSERT_TRUE(!sysEvent->GetEventIntArrayValue("UINT_ARRAY1", dest3));
    ASSERT_TRUE(dest3.empty());
    std::vector<int64_t> dest4;
    ASSERT_TRUE(sysEvent->GetEventIntArrayValue("UINT_ARRAY2", dest4));
    ASSERT_EQ(dest4, ORIGIN_INT_VEC);
    std::vector<int64_t> dest5;
    ASSERT_TRUE(!sysEvent->GetEventIntArrayValue("FLOAT_ARRAY1", dest5));
    ASSERT_TRUE(dest5.empty());
    std::vector<int64_t> dest6;
    ASSERT_TRUE(sysEvent->GetEventIntArrayValue("FLOAT_ARRAY2", dest6));
    ASSERT_EQ(dest6, ORIGIN_DOUBLE_TO_INT_VEC);
    std::vector<int64_t> dest7;
    ASSERT_TRUE(!sysEvent->GetEventIntArrayValue("STR_ARRAY", dest7));
    ASSERT_TRUE(dest7.empty());
    std::vector<int64_t> dest8;
    ASSERT_TRUE(sysEvent->GetEventIntArrayValue("EMPTY_ARRAY", dest8));
    ASSERT_TRUE(dest8.empty());
}

/**
 * @tc.name: TestSysEventValueParse009
 * @tc.desc: Parse base value as uint64_t array from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse009, testing::ext::TestSize.Level3)
{
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_TRUE(sysEvent != nullptr);
    std::vector<uint64_t> dest1;
    ASSERT_TRUE(!sysEvent->GetEventUintArrayValue("INT_ARRAY1", dest1));
    ASSERT_TRUE(dest1.empty());
    std::vector<uint64_t> dest2;
    ASSERT_TRUE(sysEvent->GetEventUintArrayValue("INT_ARRAY2", dest2));
    ASSERT_EQ(dest2, ORIGIN_UINT_VEC);
    std::vector<uint64_t> dest3;
    ASSERT_TRUE(sysEvent->GetEventUintArrayValue("UINT_ARRAY1", dest3));
    ASSERT_EQ(dest3.size(), 2); // test value
    ASSERT_TRUE((dest3[0] == std::numeric_limits<uint64_t>::min()) &&
        (dest3[1] == std::numeric_limits<uint64_t>::max()));
    std::vector<uint64_t> dest4;
    ASSERT_TRUE(sysEvent->GetEventUintArrayValue("UINT_ARRAY2", dest4));
    ASSERT_EQ(dest4, ORIGIN_UINT_VEC);
    std::vector<uint64_t> dest5;
    ASSERT_TRUE(!sysEvent->GetEventUintArrayValue("FLOAT_ARRAY1", dest5));
    ASSERT_TRUE(dest5.empty());
    std::vector<uint64_t> dest6;
    ASSERT_TRUE(sysEvent->GetEventUintArrayValue("FLOAT_ARRAY2", dest6));
    ASSERT_EQ(dest6, ORIGIN_DOUBLE_TO_UINT_VEC);
    std::vector<uint64_t> dest7;
    ASSERT_TRUE(!sysEvent->GetEventUintArrayValue("STR_ARRAY", dest7));
    ASSERT_TRUE(dest7.empty());
    std::vector<uint64_t> dest8;
    ASSERT_TRUE(sysEvent->GetEventUintArrayValue("EMPTY_ARRAY", dest8));
    ASSERT_TRUE(dest8.empty());
}

/**
 * @tc.name: TestSysEventValueParse010
 * @tc.desc: Parse base value as double array from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse010, testing::ext::TestSize.Level3)
{
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_TRUE(sysEvent != nullptr);
    std::vector<double> dest1;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("INT_ARRAY1", dest1));
    ASSERT_EQ(dest1.size(), 2); // test value
    ASSERT_EQ(dest1[0], std::numeric_limits<int64_t>::min());
    ASSERT_EQ(dest1[1], std::numeric_limits<int64_t>::max());
    std::vector<double> dest2;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("INT_ARRAY2", dest2));
    ASSERT_EQ(dest2, ORIGIN_INT_TO_DOUBLE_VEC);
    std::vector<double> dest3;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("UINT_ARRAY1", dest3));
    ASSERT_EQ(dest3.size(), 2); // test value
    ASSERT_EQ(dest3[0], std::numeric_limits<uint64_t>::min());
    ASSERT_EQ(dest3[1], std::numeric_limits<uint64_t>::max());
    std::vector<double> dest4;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("UINT_ARRAY2", dest4));
    ASSERT_EQ(dest4, ORIGIN_INT_TO_DOUBLE_VEC);
    std::vector<double> dest5;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("FLOAT_ARRAY1", dest5));
    ASSERT_EQ(dest5.size(), 2); // test value
    ASSERT_EQ(dest5[0], (static_cast<double>(std::numeric_limits<int64_t>::min()) * SCALE_FACTOR));
    ASSERT_EQ(dest5[1], (static_cast<double>(std::numeric_limits<uint64_t>::max()) * SCALE_FACTOR));
    std::vector<double> dest6;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("FLOAT_ARRAY2", dest6));
    ASSERT_EQ(dest6, ORIGIN_DOUBLE_VEC);
    std::vector<double> dest7;
    ASSERT_TRUE(!sysEvent->GetEventDoubleArrayValue("STR_ARRAY", dest7));
    ASSERT_TRUE(dest7.empty());
    std::vector<double> dest8;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("EMPTY_ARRAY", dest8));
    ASSERT_TRUE(dest8.empty());
}

/**
 * @tc.name: TestSysEventValueParse011
 * @tc.desc: Parse base value as string array from sys event
 * @tc.type: FUNC
 * @tc.require: issueI7V7ZA
 */
HWTEST_F(SysEventTest, TestSysEventValueParse011, testing::ext::TestSize.Level3)
{
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_TRUE(sysEvent != nullptr);
    std::vector<std::string> dest1;
    ASSERT_TRUE(!sysEvent->GetEventStringArrayValue("INT_ARRAY1", dest1));
    ASSERT_TRUE(dest1.empty());
    std::vector<std::string> dest2;
    ASSERT_TRUE(!sysEvent->GetEventStringArrayValue("INT_ARRAY2", dest2));
    ASSERT_TRUE(dest2.empty());
    std::vector<std::string> dest3;
    ASSERT_TRUE(!sysEvent->GetEventStringArrayValue("UINT_ARRAY1", dest3));
    ASSERT_TRUE(dest3.empty());
    std::vector<std::string> dest4;
    ASSERT_TRUE(!sysEvent->GetEventStringArrayValue("UINT_ARRAY2", dest4));
    ASSERT_TRUE(dest4.empty());
    std::vector<std::string> dest5;
    ASSERT_TRUE(!sysEvent->GetEventStringArrayValue("FLOAT_ARRAY1", dest5));
    ASSERT_TRUE(dest5.empty());
    std::vector<std::string> dest6;
    ASSERT_TRUE(!sysEvent->GetEventStringArrayValue("FLOAT_ARRAY2", dest6));
    ASSERT_TRUE(dest6.empty());
    std::vector<std::string> dest7;
    ASSERT_TRUE(sysEvent->GetEventStringArrayValue("STR_ARRAY", dest7));
    std::vector<std::string> origin = {"STR1", "STR2", "STR3"};
    ASSERT_EQ(dest7, origin);
    std::vector<std::string> dest8;
    ASSERT_TRUE(sysEvent->GetEventStringArrayValue("EMPTY_ARRAY", dest8));
    ASSERT_TRUE(dest8.empty());
}

/**
 * @tc.name: TestSysEventValueParse012
 * @tc.desc: test param interface of sysevent
 * @tc.type: FUNC
 * @tc.require: IBEQMI
 */
HWTEST_F(SysEventTest, TestSysEventValueParse012, testing::ext::TestSize.Level3)
{
    const std::string testParamName("test_new_param");
    const std::string testParamValue("any value");
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_FALSE(sysEvent->IsParamExist(testParamName));

    sysEvent->SetEventValue(testParamName, testParamValue);
    ASSERT_TRUE(sysEvent->IsParamExist(testParamName));
    ASSERT_EQ(testParamValue, sysEvent->GetEventValue(testParamName));

    sysEvent->RemoveParam(testParamName);
    ASSERT_FALSE(sysEvent->IsParamExist(testParamName));
    ASSERT_EQ("", sysEvent->GetEventValue(testParamName));
}

/**
 * @tc.name: TestSysEventTranslation01
 * @tc.desc: Test translation from sys event to json string
 * @tc.type: FUNC
 * @tc.require: issueI91RBZ
 */
HWTEST_F(SysEventTest, TestSysEventTranslation01, testing::ext::TestSize.Level3)
{
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_TRUE(sysEvent != nullptr);
    auto jsonStrOrigin = sysEvent->AsJsonStr();
    auto jsonStrBeforeValueAppend = sysEvent->AsJsonStr();
    ASSERT_EQ(jsonStrOrigin, jsonStrBeforeValueAppend);
    sysEvent->SetEventValue("TEST_KEY", "test value1");
    auto jsonStrAfterValueAppend = sysEvent->AsJsonStr();
    auto foundRet = jsonStrBeforeValueAppend.find("\"TEST_KEY\":\"test value1\"");
    ASSERT_TRUE(foundRet == std::string::npos);
    foundRet = jsonStrAfterValueAppend.find("\"TEST_KEY\":\"test value1\"");
    ASSERT_TRUE(foundRet != std::string::npos);
    sysEvent->SetEventValue("TEST_KEY", "test value2");
    jsonStrAfterValueAppend = sysEvent->AsJsonStr();
    foundRet = jsonStrAfterValueAppend.find("\"TEST_KEY\":\"test value1\"");
    ASSERT_TRUE(foundRet == std::string::npos);
    foundRet = jsonStrAfterValueAppend.find("\"TEST_KEY\":\"test value2\"");
    ASSERT_TRUE(foundRet != std::string::npos);
}

/**
 * @tc.name: TestSysEventTranslation02
 * @tc.desc: Test translation from sys event to binary raw data
 * @tc.type: FUNC
 * @tc.require: issueI91RBZ
 */
HWTEST_F(SysEventTest, TestSysEventTranslation02, testing::ext::TestSize.Level3)
{
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_TRUE(sysEvent != nullptr);
    auto rawData = sysEvent->AsRawData();
    int32_t dataLength = *(reinterpret_cast<int32_t*>(rawData));
    ASSERT_TRUE(rawData != nullptr);
    auto rawDataBeforeValueAppend = sysEvent->AsRawData();
    ASSERT_TRUE(rawDataBeforeValueAppend != nullptr);
    ASSERT_EQ(dataLength, *(reinterpret_cast<int32_t*>(rawDataBeforeValueAppend)));
    sysEvent->SetEventValue("TEST_KEY", "test value1");
    auto rawDataAfterValueAppend = sysEvent->AsRawData();
    ASSERT_TRUE(rawDataAfterValueAppend != nullptr);
    int32_t dataLengthAfterValueAppend = *(reinterpret_cast<int32_t*>(rawDataAfterValueAppend));
    ASSERT_NE(dataLength, dataLengthAfterValueAppend);
    sysEvent->SetEventValue("TEST_KEY", "test value123");
    auto rawDataAfterValueAppendNew = sysEvent->AsRawData();
    int32_t dataLengthAfterValueAppendNew = *(reinterpret_cast<int32_t*>(rawDataAfterValueAppendNew));
    ASSERT_NE(dataLengthAfterValueAppend, dataLengthAfterValueAppendNew);
}

/**
 * @tc.name: TestSetIdAndSetLog001
 * @tc.desc: Test SetId & SetLog apis of SysEvent
 * @tc.type: FUNC
 * @tc.require: issueIAH9IC
 */
HWTEST_F(SysEventTest, TestSetIdAndSetLog001, testing::ext::TestSize.Level3)
{
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_TRUE(sysEvent != nullptr);
    uint64_t id = 1; // 1 is a test id value
    sysEvent->SetId(id);
    uint8_t log = 0; // 0 is a test log value
    sysEvent->SetLog(log);
    auto eventStr = sysEvent->AsJsonStr();
    ASSERT_NE(eventStr, "");
    std::string matchedIdContent = std::string("\"id_\":\"00000000000000000001\"");
    ASSERT_NE(eventStr.find(matchedIdContent), std::string::npos);
    std::string matchedLogContent = std::string("\"log_\":") + std::to_string(log);
    ASSERT_NE(eventStr.find(matchedLogContent), std::string::npos);
}

/**
 * @tc.name: TestEventPeriodSeqInfo001
 * @tc.desc: Test SetEventPeriodSeqInfo & GetEventPeriodSeqInfo & UpdatePeriodSeqInfoToRawData apis of SysEvent
 * @tc.type: FUNC
 * @tc.require: issueIBUPS7
 */
HWTEST_F(SysEventTest, TestEventPeriodSeqInfo001, testing::ext::TestSize.Level3)
{
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, GetOriginTestString());
    ASSERT_NE(sysEvent, nullptr);
    auto eventPeriodSeqInfo = sysEvent->GetEventPeriodSeqInfo();
    ASSERT_TRUE(eventPeriodSeqInfo.timeStamp.empty());
    EventPeriodSeqInfo periodSeqInfo {"3025010101"};
    sysEvent->SetEventPeriodSeqInfo(periodSeqInfo);
    eventPeriodSeqInfo = sysEvent->GetEventPeriodSeqInfo();
    ASSERT_EQ(eventPeriodSeqInfo.timeStamp, "3025010101");
    ASSERT_TRUE(sysEvent->GetEventValue("period_seq_").empty());
    sysEvent->SetEventValue("period_seq_", sysEvent->GetValue("period_seq_"));
    ASSERT_EQ(sysEvent->GetEventValue("period_seq_"), "3025010101");
}

/**
 * @tc.name: TestEventReportInterval001
 * @tc.desc: Test SetReportInterval & GetReportInterval apis of SysEvent
 * @tc.type: FUNC
 * @tc.require: issueICI4CO
 */
HWTEST_F(SysEventTest, TestEventReportInterval001, testing::ext::TestSize.Level3)
{
    std::string jsonStr = R"~({"domain_":"TEST_DEMO", "name_":"TEST_NAME", "type_":1, "tz_":"+0800",
        "time_":1620271291188,
        "pid_":1, "tid_":1, "traceid_":"f0ed6160bb2df3a", "spanid_":"11", "pspanid_":"12", "trace_flag_":1,
        "reportInterval_":-1})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_EQ(sysEvent->GetReportInterval(), UNINIT_REPORT_INTERVAL);
    int reportIntervalVal = 1000; //1000 is a test value
    sysEvent->SetReportInterval(reportIntervalVal);
    ASSERT_EQ(sysEvent->GetReportInterval(), reportIntervalVal);
}

/**
 * @tc.name: TestSysEventTagAndSeq001
 * @tc.desc: Test SetSeq, SetTag and GetTag of SysEvent
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(SysEventTest, TestSysEventTagAndSeq001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create sys event and set tag and seq.
     * @tc.expected: tag is empty before set and equals the set value after set.
     */
    std::string jsonStr = R"~({"domain_":"TEST_DEMO", "name_":"TEST_NAME", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":1, "tid_":1, "seq_":100})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent->GetTag().empty());

    std::string tag = "TEST_TAG";
    sysEvent->SetTag(tag);
    ASSERT_EQ(sysEvent->GetTag(), tag);

    sysEvent->SetTag("");
    ASSERT_TRUE(sysEvent->GetTag().empty());

    int64_t seq = 100; // 100 is a test value
    sysEvent->SetSeq(seq);
    ASSERT_EQ(sysEvent->GetSeq(), seq);
}

/**
 * @tc.name: TestSysEventLevelAndPrivacy001
 * @tc.desc: Test GetLevel and GetPrivacy with default and set values
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(SysEventTest, TestSysEventLevelAndPrivacy001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create sys event and check level and privacy defaults.
     * @tc.steps: step2. set level and privacy then check them again.
     * @tc.expected: defaults are empty and zero, setters take effect.
     */
    std::string jsonStr = R"~({"domain_":"TEST_DEMO", "name_":"TEST_NAME", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":1, "tid_":1, "seq_":100})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent->GetLevel().empty());
    ASSERT_EQ(sysEvent->GetPrivacy(), 0);

    sysEvent->SetLevel("CRITICAL");
    ASSERT_EQ(sysEvent->GetLevel(), "CRITICAL");

    uint8_t privacy = 2; // 2 is a test value
    sysEvent->SetPrivacy(privacy);
    ASSERT_EQ(sysEvent->GetPrivacy(), privacy);
}

/**
 * @tc.name: TestSysEventVersionAndBuilder001
 * @tc.desc: Test GetSysVersion, GetPatchVersion and InitBuilder
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(SysEventTest, TestSysEventVersionAndBuilder001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create sys event without version, check version getters and builder.
     * @tc.expected: versions are empty without injection, builder init succeeds.
     */
    std::string jsonStr = R"~({"domain_":"TEST_DEMO", "name_":"TEST_NAME", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":1, "tid_":1, "seq_":100})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent->GetSysVersion().empty());
    ASSERT_TRUE(sysEvent->GetPatchVersion().empty());
}

/**
 * @tc.name: TestSysEventVersionAndBuilder002
 * @tc.desc: Test version getters with the constructor that injects versions
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(SysEventTest, TestSysEventVersionAndBuilder002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create sys event with raw data and injected versions.
     * @tc.expected: version getters return the injected values.
     */
    std::string jsonStr = R"~({"domain_":"TEST_DEMO", "name_":"TEST_NAME", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":1, "tid_":1, "seq_":100})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    int64_t seq = 1; // 1: test seq
    std::string sysVersion = "5.0.0";
    std::string patchVersion = "1.0.1";
    auto versionEvent = std::make_shared<SysEvent>("SysEventSource", nullptr,
        sysEvent->rawData_, seq, sysVersion, patchVersion);
    ASSERT_EQ(versionEvent->GetSysVersion(), sysVersion);
    ASSERT_EQ(versionEvent->GetPatchVersion(), patchVersion);
    ASSERT_EQ(versionEvent->GetSeq(), seq);
}
/**
 * @tc.name: SysEventJsonApiTest001
 * @tc.desc: Test SysEventCreator build and SysEvent AsJsonStr content
 * @tc.type: FUNC
 */
HWTEST_F(SysEventTest, SysEventJsonApiTest001, testing::ext::TestSize.Level3)
{
    SysEventCreator creator("JSONTEST_DOMAIN", "JSONTEST_NAME", SysEventCreator::FAULT);
    creator.SetKeyValue("intKey", int64_t(123));
    creator.SetKeyValue("strKey", std::string("abc"));
    creator.SetKeyValue("doubleKey", 1.5);
    creator.SetKeyValue("boolKey", true);
    SysEvent event("sender", nullptr, creator);
    event.SetTag("JSONTAG");
    event.SetLevel("CRITICAL");
    int64_t seq = 42;
    event.SetEventSeq(seq);
    auto jsonStr = event.AsJsonStr();
    ASSERT_TRUE(jsonStr.find("JSONTEST_DOMAIN") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("JSONTEST_NAME") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("\"intKey\":123") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("\"strKey\":\"abc\"") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("JSONTAG") != std::string::npos);
    ASSERT_TRUE(jsonStr.find("CRITICAL") != std::string::npos);
    // raw data interface
    ASSERT_NE(event.AsRawData(), nullptr);
    // event info accessors
    ASSERT_EQ(event.GetTag(), "JSONTAG");
}

/**
 * @tc.name: TestSysEventTypedGetters001
 * @tc.desc: Test typed value getters of SysEvent with arrays and missing keys
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(SysEventTest, TestSysEventTypedGetters001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a sys event carrying arrays and scalars of all types.
     * @tc.steps: step2. read every typed getter with a valid key and a missing key.
     * @tc.expected: valid keys return stored values, missing keys return defaults.
     */
    std::string jsonStr = R"~({"domain_" : "TEST_DEMO", "name_" : "ARR_NAME", "type_" : 1, "tz_" : "+0800",
        "time_" : 1620271291188, "pid_" : 1, "tid_" : 1, "seq_" : 100, "num" : 42, "neg" : -3, "dnum" : 2.5,
        "str" : txt", "iarr" : [1, -2, 3], "uarr" : [7, 8, 9], "farr" : [1.5, 2.5, 3.5], "sarr" : ["a", "b", "c"]})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);

    std::vector<int64_t> intVec;
    ASSERT_TRUE(sysEvent->GetEventIntArrayValue("iarr", intVec));
    ASSERT_EQ(intVec.size(), 3UL);
    ASSERT_EQ(intVec[1], -2);
    std::vector<uint64_t> uintVec;
    ASSERT_TRUE(sysEvent->GetEventUintArrayValue("uarr", uintVec));
    ASSERT_EQ(uintVec.size(), 3UL);
    std::vector<double> dblVec;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("farr", dblVec));
    ASSERT_EQ(dblVec.size(), 3UL);
    std::vector<std::string> strVec;
    ASSERT_TRUE(sysEvent->GetEventStringArrayValue("sarr", strVec));
    ASSERT_EQ(strVec.size(), 3UL);

    ASSERT_EQ(sysEvent->GetEventIntValue("num"), 42);
    ASSERT_EQ(sysEvent->GetEventIntValue("neg"), -3);
    ASSERT_EQ(sysEvent->GetEventUintValue("num"), 42UL);
    ASSERT_DOUBLE_EQ(sysEvent->GetEventDoubleValue("dnum"), 2.5);
    ASSERT_EQ(sysEvent->GetEventValue("str"), "txt");

    // missing keys fall back to defaults
    ASSERT_FALSE(sysEvent->GetEventIntArrayValue("no_key", intVec));
    ASSERT_FALSE(sysEvent->GetEventUintArrayValue("no_key", uintVec));
    ASSERT_FALSE(sysEvent->GetEventDoubleArrayValue("no_key", dblVec));
    ASSERT_FALSE(sysEvent->GetEventStringArrayValue("no_key", strVec));
    ASSERT_EQ(sysEvent->GetEventIntValue("no_key"), 0);
    ASSERT_EQ(sysEvent->GetEventUintValue("no_key"), 0UL);
    ASSERT_DOUBLE_EQ(sysEvent->GetEventDoubleValue("no_key"), 0.0);
    ASSERT_EQ(sysEvent->GetEventValue("no_key"), "");

    // cross type fallbacks
    ASSERT_EQ(sysEvent->GetEventIntValue("dnum"), 2); // 2: truncated double value
    ASSERT_EQ(sysEvent->GetEventUintValue("dnum"), 2UL);
    ASSERT_DOUBLE_EQ(sysEvent->GetEventDoubleValue("num"), 42.0);
    ASSERT_DOUBLE_EQ(sysEvent->GetEventDoubleValue("neg"), -3.0);
    ASSERT_DOUBLE_EQ(sysEvent->GetEventDoubleValue("str"), 0.0);
    // array getters reading arrays of another numeric type
    ASSERT_TRUE(sysEvent->GetEventIntArrayValue("uarr", intVec));
    ASSERT_EQ(intVec.size(), 3UL);
    // array getters reading a scalar key
    ASSERT_FALSE(sysEvent->GetEventIntArrayValue("num", intVec));
    ASSERT_FALSE(sysEvent->GetEventUintArrayValue("num", uintVec));
    ASSERT_FALSE(sysEvent->GetEventDoubleArrayValue("num", dblVec));
    ASSERT_FALSE(sysEvent->GetEventStringArrayValue("num", strVec));

    // a signed array with positive items feeds the int to uint fallback
    SysEventCreator creator("POS_DOMAIN", "POS_NAME", SysEventCreator::STATISTIC);
    creator.SetKeyValue("parr", std::vector<int64_t>{10, 20});
    SysEvent posEvent("sender", nullptr, creator);
    ASSERT_TRUE(posEvent.GetEventUintArrayValue("parr", uintVec));
    ASSERT_EQ(uintVec.size(), 2UL);
    ASSERT_TRUE(posEvent.GetEventIntArrayValue("parr", intVec));
    ASSERT_EQ(intVec.size(), 2UL);
}

/**
 * @tc.name: TestSysEventParamMaintain001
 * @tc.desc: Test param existence, removal and raw data update of SysEvent
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(SysEventTest, TestSysEventParamMaintain001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a sys event with two params and check existence.
     * @tc.steps: step2. remove one param and dump the event as json.
     * @tc.steps: step3. set id and log through the raw data path.
     * @tc.expected: removed param disappears from json, setters keep the event valid.
     */
    std::string jsonStr = R"~({"domain_":"TEST_DEMO", "name_":"RM_NAME", "type_":1, "tz_":"+0800",
        "time_":1620271291188, "pid_":1, "tid_":1, "seq_":100, "del":1, "keep":2})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_TRUE(sysEvent->IsParamExist("del"));
    ASSERT_FALSE(sysEvent->IsParamExist("no_key"));

    ASSERT_TRUE(sysEvent->RemoveParam("del"));
    ASSERT_TRUE(sysEvent->RemoveParam("no_key"));
    ASSERT_FALSE(sysEvent->IsParamExist("del"));
    std::string json = sysEvent->AsJsonStr();
    ASSERT_EQ(json.find("\"del\""), std::string::npos);
    ASSERT_NE(json.find("\"keep\""), std::string::npos);

    sysEvent->SetId(999);
    sysEvent->SetLog(1);
    std::string rebuilt = sysEvent->AsJsonStr();
    ASSERT_NE(rebuilt.find("RM_NAME"), std::string::npos);
    ASSERT_NE(sysEvent->AsRawData(), nullptr);
}

/**
 * @tc.name: TestSysEventEmptyEvent001
 * @tc.desc: Test SysEvent interfaces on an event without raw data
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(SysEventTest, TestSysEventEmptyEvent001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a sys event from an unparsable json string.
     * @tc.steps: step2. call setters and all typed getters on the empty event.
     * @tc.expected: every getter returns its default value without crash.
     */
    std::shared_ptr<EventRaw::RawData> nullData = nullptr;
    auto emptyEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, nullData);
    ASSERT_EQ(emptyEvent->AsRawData(), nullptr);
    emptyEvent->SetId(1);
    emptyEvent->SetLog(1);
    ASSERT_TRUE(emptyEvent->AsJsonStr().empty());

    ASSERT_TRUE(emptyEvent->RemoveParam("any"));
    ASSERT_FALSE(emptyEvent->IsParamExist("any"));
    ASSERT_EQ(emptyEvent->GetEventValue("any"), "");
    ASSERT_EQ(emptyEvent->GetEventIntValue("any"), 0);
    ASSERT_EQ(emptyEvent->GetEventUintValue("any"), 0UL);
    ASSERT_DOUBLE_EQ(emptyEvent->GetEventDoubleValue("any"), 0.0);
    std::vector<int64_t> intVec;
    std::vector<uint64_t> uintVec;
    std::vector<double> dblVec;
    std::vector<std::string> strVec;
    ASSERT_FALSE(emptyEvent->GetEventIntArrayValue("any", intVec));
    ASSERT_FALSE(emptyEvent->GetEventUintArrayValue("any", uintVec));
    ASSERT_FALSE(emptyEvent->GetEventDoubleArrayValue("any", dblVec));
    ASSERT_FALSE(emptyEvent->GetEventStringArrayValue("any", strVec));
}

/**
 * @tc.name: TestSysEventJsonEdge001
 * @tc.desc: Test sys event with zero time, reserved param names and empty arrays
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(SysEventTest, TestSysEventJsonEdge001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create an event with zero time and reserved key params.
     * @tc.steps: step2. read the empty array with every array getter.
     * @tc.steps: step3. dump json with existing tag, level and seq keys.
     * @tc.expected: empty arrays parse true, reserved keys are not appended twice.
     */
    std::string jsonStr = R"~({"domain_":"EDGE_DOMAIN", "name_":"EDGE_EVENT", "type_":1, "tz_":8,
        "time_":0, "pid_":1, "tid_":1, "tag_":"atag", "level_":"alevel", "seq_":9,
        "earr":[], "num":5})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    ASSERT_NE(sysEvent->AsRawData(), nullptr);
    std::vector<int64_t> intVec;
    ASSERT_TRUE(sysEvent->GetEventIntArrayValue("earr", intVec));
    ASSERT_TRUE(intVec.empty());
    std::vector<uint64_t> uintVec;
    ASSERT_TRUE(sysEvent->GetEventUintArrayValue("earr", uintVec));
    std::vector<double> dblVec;
    ASSERT_TRUE(sysEvent->GetEventDoubleArrayValue("earr", dblVec));
    std::vector<std::string> strVec;
    ASSERT_TRUE(sysEvent->GetEventStringArrayValue("earr", strVec));

    sysEvent->SetTag("atag");
    sysEvent->SetLevel("CRITICAL");
    sysEvent->SetEventSeq(9);
    std::string json = sysEvent->AsJsonStr();
    ASSERT_NE(json.find("atag"), std::string::npos);

    // an empty json string still builds a minimal event
    auto blankEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, std::string(""));
    ASSERT_NE(blankEvent->AsRawData(), nullptr);
    // the builder is created lazily, setters reach the builder path
    ASSERT_EQ(blankEvent->GetEventValue("any"), "");
    blankEvent->SetId(1);
    blankEvent->SetLog(1);
    ASSERT_FALSE(blankEvent->AsJsonStr().empty());

    // setting the same report interval twice takes the equal branch
    blankEvent->SetReportInterval(3);
    blankEvent->SetReportInterval(3);
    ASSERT_EQ(blankEvent->GetReportInterval(), 3);
}

} // HiviewDFX
} // OHOS
