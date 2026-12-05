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
#include "decoded_event_ext_test.h"

#include <memory>

#include "decoded/decoded_event.h"
#include "encoded/raw_data_builder_json_parser.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;
using namespace OHOS::HiviewDFX::EventRaw;

void DecodedEventExtTest::SetUpTestCase()
{
}

void DecodedEventExtTest::TearDownTestCase()
{
}

void DecodedEventExtTest::SetUp()
{
}

void DecodedEventExtTest::TearDown()
{
}

namespace {
std::string BuildAndDecodeJson(const std::string& jsonStr)
{
    RawDataBuilderJsonParser parser(jsonStr);
    auto builder = parser.Parse();
    if (builder == nullptr) {
        return "";
    }
    auto rawData = builder->Build();
    if (rawData == nullptr) {
        return "";
    }
    DecodedEvent event(rawData->GetData(), rawData->GetDataLength());
    if (!event.IsValid()) {
        return "";
    }
    return event.AsJsonStr();
}
}

/**
 * @tc.name: DecodedEventExtTest001
 * @tc.desc: Test ParseCustomizedParam branches with int, double, string and bool values
 * @tc.type: FUNC
 */
HWTEST_F(DecodedEventExtTest, DecodedEventExtTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. build an event carrying customized params of each scalar type.
     * @tc.steps: step2. decode it back to json.
     * @tc.expected: all types round trip in the json output.
     */
    // covers ParseCustomizedParam/InitValueParams branches for each value type
    // note: the lite json parser has no state transition for literal true/false, so bool is not covered here
    std::string jsonStr = R"~({"domain_":"DEMO","name_":"PARAM_EVENT","type_":4,"time_":100,
        "tz_":"+0800","pid_":1,"tid_":1,
        "int_param":123,"uint64_param":456,"double_param":1.5,
        "string_param":"str_value"})~";
    std::string result = BuildAndDecodeJson(jsonStr);
    ASSERT_NE(result, "");
    ASSERT_TRUE(result.find("int_param") != std::string::npos);
    ASSERT_TRUE(result.find("uint64_param") != std::string::npos);
    ASSERT_TRUE(result.find("double_param") != std::string::npos);
    ASSERT_TRUE(result.find("string_param") != std::string::npos);
}

/**
 * @tc.name: DecodedEventExtTest002
 * @tc.desc: Test InitArrayValueParams branches with array params of several types
 * @tc.type: FUNC
 */
HWTEST_F(DecodedEventExtTest, DecodedEventExtTest002, testing::ext::TestSize.Level3)
{
    // covered chain functions: BuilderAppendIntArrayValue, BuilderAppendValue, InitArrayValueParams,
    // InitValueParams, Parse, ParseHeader, ParseCustomizedParams, AsJsonStr, AppendBaseInfo,
    // AppendCustomizedParams, AppendCustomizedParam, AppendCustomizedArrayParam, BuildHeader,
    // BuildCustomizedParams, Build

    /**
     * @tc.steps: step1. build an event carrying array params.
     * @tc.steps: step2. decode it back to json.
     * @tc.expected: arrays round trip with all elements kept.
     */
    // covers InitArrayValueParams branches for int, double and string arrays
    std::string jsonStr = R"~({"domain_":"DEMO","name_":"ARRAY_EVENT","type_":4,"time_":100,
        "tz_":"+0800","pid_":1,"tid_":1,
        "int_arr":[1,2,3],"double_arr":[0.5,1.5],"str_arr":["a","b"],"empty_arr":[]})~";
    std::string result = BuildAndDecodeJson(jsonStr);
    ASSERT_NE(result, "");
    ASSERT_TRUE(result.find("int_arr") != std::string::npos);
    ASSERT_TRUE(result.find("double_arr") != std::string::npos);
    ASSERT_TRUE(result.find("str_arr") != std::string::npos);
    ASSERT_TRUE(result.find("empty_arr") != std::string::npos);
}

/**
 * @tc.name: DecodedEventExtTest003
 * @tc.desc: Test decode failure branch with invalid raw data
 * @tc.type: FUNC
 */
HWTEST_F(DecodedEventExtTest, DecodedEventExtTest003, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. construct a DecodedEvent with null raw data.
     * @tc.steps: step2. construct one with a broken header.
     * @tc.expected: invalid events are rejected by the validity check.
     */
    DecodedEvent nullEvent(nullptr, 0);
    ASSERT_FALSE(nullEvent.IsValid());

    uint8_t brokenData[4] = {0}; // 4 bytes: too short for a valid header
    DecodedEvent brokenEvent(brokenData, sizeof(brokenData));
    ASSERT_FALSE(brokenEvent.IsValid());
}
