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
#include "raw_data_builder_ext_test.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "decoded/decoded_event.h"
#include "encoded/encoded_param.h"
#include "encoded/raw_data_builder.h"
#include "encoded/raw_data_builder_json_parser.h"

namespace OHOS {
namespace HiviewDFX {
using namespace EventRaw;
namespace {
const std::string TEST_DOMAIN = "DEMO2";
const std::string TEST_NAME = "NAME2";
}

void RawDataBuilderExtTest::SetUpTestCase()
{
}

void RawDataBuilderExtTest::TearDownTestCase()
{
}

void RawDataBuilderExtTest::SetUp()
{
}

void RawDataBuilderExtTest::TearDown()
{
}

/**
 * @tc.name: BuilderBaseInfoAppendTest001
 * @tc.desc: Test all base info append interfaces and param maintenance of RawDataBuilder
 * @tc.type: FUNC
 */
HWTEST_F(RawDataBuilderExtTest, BuilderBaseInfoAppendTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. append all base info fields and trace info into a builder.
     * @tc.steps: step2. append, replace and remove value params, then build raw data.
     * @tc.expected: built raw data is decodable and param count matches the maintenance.
     */
    // covered chain functions: AppendDomain, AppendName, AppendType, AppendTimeStamp, AppendTimeZone,
    // AppendUid, AppendPid, AppendTid, AppendLog, AppendId, AppendTraceId, AppendSpanId, AppendPSpanId,
    // AppendTraceFlag, AppendTraceInfo, AppendValue, RemoveParam, GetValue, GetParamCnt, Build,
    // BuildHeader, BuildCustomizedParams, InitValueParams, InitArrayValueParams
    RawDataBuilder builder(TEST_DOMAIN, TEST_NAME, 4);
    builder.AppendType(3).AppendTimeStamp(1502603794820).AppendTimeZone(std::string("+0800")).
        AppendTimeZone(static_cast<uint8_t>(8)).AppendUid(100).AppendPid(200).AppendTid(300).AppendLog(1);
    builder.AppendId(17835276947892625495ULL).AppendId(std::string("id_str"));
    builder.AppendTraceId(1).AppendSpanId(2).AppendPSpanId(3).AppendTraceFlag(4);
    builder.AppendTraceInfo(11, 22, 33, 44);
    ASSERT_EQ(builder.GetDomain(), TEST_DOMAIN);
    ASSERT_EQ(builder.GetName(), TEST_NAME);
    ASSERT_EQ(builder.GetEventType(), 3);
    ASSERT_EQ(builder.GetTraceInfo().traceId, 11U);

    builder.AppendValue<uint64_t>("U64", 100);
    builder.AppendValue<std::string>("STR", "text");
    builder.AppendValue(std::make_shared<StringEncodedParam>("STR", "replaced")); // same key replaced
    builder.AppendValue(nullptr); // null param guard
    builder.AppendValue<double>("DBL", 1.5);
    builder.RemoveParam("U64"); // remove an existing param
    builder.RemoveParam("NO_SUCH_KEY"); // remove a missing param
    ASSERT_EQ(builder.GetParamCnt(), 2UL);
    ASSERT_NE(builder.GetValue("STR"), nullptr);
    ASSERT_EQ(builder.GetValue("U64"), nullptr);

    auto rawData = builder.Build();
    ASSERT_NE(rawData, nullptr);
    RawDataBuilder fromRaw(rawData);
    ASSERT_EQ(fromRaw.GetDomain(), TEST_DOMAIN);
    DecodedEvent event(rawData->GetData(), rawData->GetDataLength());
    ASSERT_TRUE(event.IsValid());
}

/**
 * @tc.name: BuilderJsonParserEscapeTest001
 * @tc.desc: Test RawDataBuilderJsonParser with escaped quotes and mixed arrays
 * @tc.type: FUNC
 */
HWTEST_F(RawDataBuilderExtTest, BuilderJsonParserEscapeTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. parse an event json with escaped quotes and typed arrays.
     * @tc.steps: step2. read back the parsed values and build raw data.
     * @tc.expected: escaped strings are restored and arrays keep their types.
     */
    // covered chain functions: Parse, InitNoneStatus, InitRunStatus, InitKeyParseStatus,
    // InitValueParseStatus, InitStringParseStatus, InitDoubleParseStatus, InitIntParseStatus,
    // InitArrayParseSatus, InitStringItemParseStatus, InitDoubleItemParseStatus, InitIntItemParseStatus,
    // InitEscapeCharParseStatus, InitEscapeCharItemParseStatus, InitParamHandlers, HandleStatusNone,
    // HandleStatusKeyParse, HandleStatusRun, HandleStatusValueParse, HandleStatusArrayParse,
    // HandleStatusStringParse, HandleStatusStringItemParse, HandleStatusValueAppend, AppendValueToBuilder,
    // BuilderAppendStringValue, BuilderAppendIntValue, BuilderAppendFloatingValue,
    // BuilderAppendStringArrayValue, BuilderAppendIntArrayValue, BuilderAppendFloatingArrayValue
    std::string rawSysEventStr = R"~({"domain_":"DEMO","name_":"EVT","type_":1,
        "escstr":"a\"b","escarr":["x\"y","z"],"neg":-9,"iarr":[1,-2],"farr":[1.5,2.5],"uarr":[7,8]})~";
    auto parser = std::make_shared<RawDataBuilderJsonParser>(rawSysEventStr);
    auto builder = parser->Parse();
    ASSERT_NE(builder, nullptr);

    // the lite parser keeps the escape sequence in the value instead of unescaping it
    std::string escVal;
    ASSERT_TRUE(builder->ParseValueByKey<std::string>("escstr", escVal));
    ASSERT_EQ(escVal, "a\\\"b");
    std::vector<std::string> escArr;
    ASSERT_TRUE(builder->ParseValueByKey<std::vector<std::string>>("escarr", escArr));
    ASSERT_EQ(escArr.size(), 2UL); // 2: items of the escaped string array
    ASSERT_EQ(escArr[0], "x\\\"y");
    int64_t negVal = 0;
    ASSERT_TRUE(builder->ParseValueByKey<int64_t>("neg", negVal));
    ASSERT_EQ(negVal, -9);
    std::vector<int64_t> intArr;
    ASSERT_TRUE(builder->ParseValueByKey<std::vector<int64_t>>("iarr", intArr));
    ASSERT_EQ(intArr.size(), 2UL);
    std::vector<double> dblArr;
    ASSERT_TRUE(builder->ParseValueByKey<std::vector<double>>("farr", dblArr));
    ASSERT_EQ(dblArr.size(), 2UL);
    std::vector<uint64_t> uintArr;
    ASSERT_TRUE(builder->ParseValueByKey<std::vector<uint64_t>>("uarr", uintArr));
    ASSERT_EQ(uintArr.size(), 2UL);

    auto rawData = builder->Build();
    ASSERT_NE(rawData, nullptr);
    DecodedEvent event(rawData->GetData(), rawData->GetDataLength());
    ASSERT_TRUE(event.IsValid());
}
} // namespace HiviewDFX
} // namespace OHOS
