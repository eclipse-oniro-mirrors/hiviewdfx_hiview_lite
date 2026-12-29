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

/**
 * @tc.name: BuilderBaseInfoParseTest001
 * @tc.desc: Test ParseValueByKey for all base info keys with matched and mismatched types
 * @tc.type: FUNC
 */
HWTEST_F(RawDataBuilderExtTest, BuilderBaseInfoParseTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. build an event with trace info and full base info fields.
     * @tc.steps: step2. parse every base info key back with the matching type.
     * @tc.steps: step3. parse base keys with mismatched types and unknown keys.
     * @tc.expected: matched types succeed, mismatched types and unknown keys fail.
     */
    RawDataBuilder builder(TEST_DOMAIN, TEST_NAME, 1);
    builder.AppendType(2).AppendTimeStamp(1234567890).AppendTimeZone(static_cast<uint8_t>(8));
    builder.AppendUid(9).AppendPid(10).AppendTid(11).AppendLog(0).AppendId(77);
    builder.AppendTraceInfo(21, 22, 23, 24);

    std::string strVal;
    ASSERT_TRUE(builder.ParseValueByKey<std::string>("domain_", strVal));
    ASSERT_EQ(strVal, TEST_DOMAIN);
    ASSERT_TRUE(builder.ParseValueByKey<std::string>("name_", strVal));
    ASSERT_EQ(strVal, TEST_NAME);
    int64_t typeVal = 0;
    ASSERT_TRUE(builder.ParseValueByKey<int64_t>("type_", typeVal));
    ASSERT_EQ(typeVal, 2);
    uint64_t numVal = 0;
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("time_", numVal));
    ASSERT_EQ(numVal, 1234567890UL);
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("id_", numVal));
    ASSERT_EQ(numVal, 77UL);
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("pid_", numVal));
    ASSERT_EQ(numVal, 10UL);
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("tid_", numVal));
    ASSERT_EQ(numVal, 11UL);
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("uid_", numVal));
    ASSERT_EQ(numVal, 9UL);
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("log_", numVal));
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("traceid_", numVal));
    ASSERT_EQ(numVal, 21UL);
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("spanid_", numVal));
    ASSERT_EQ(numVal, 22UL);
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("pspanid_", numVal));
    ASSERT_EQ(numVal, 23UL);
    ASSERT_TRUE(builder.ParseValueByKey<uint64_t>("trace_flag_", numVal));
    ASSERT_EQ(numVal, 24UL);
    ASSERT_TRUE(builder.ParseValueByKey<std::string>("traceid_", strVal));
    ASSERT_TRUE(builder.ParseValueByKey<std::string>("spanid_", strVal));
    ASSERT_TRUE(builder.ParseValueByKey<std::string>("pspanid_", strVal));

    // mismatched types
    ASSERT_FALSE(builder.ParseValueByKey<std::string>("pid_", strVal));
    ASSERT_FALSE(builder.ParseValueByKey<uint64_t>("domain_", numVal));
    std::vector<uint64_t> vecVal;
    ASSERT_FALSE(builder.ParseValueByKey<std::vector<uint64_t>>("pid_", vecVal));
    // unknown keys
    ASSERT_FALSE(builder.ParseValueByKey<uint64_t>("no_such_key_", numVal));
    ASSERT_FALSE(builder.ParseValueByKey<std::string>("no_such_key_", strVal));
}

/**
 * @tc.name: BuilderArrayRoundTripTest001
 * @tc.desc: Test append and parse of array params of every supported type
 * @tc.type: FUNC
 */
HWTEST_F(RawDataBuilderExtTest, BuilderArrayRoundTripTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. append arrays of uint64, int64, double and string into a builder.
     * @tc.steps: step2. parse each array back with the matching type and a mismatched type.
     * @tc.steps: step3. build raw data and decode it as a json string.
     * @tc.expected: arrays round trip with the right types and the json contains them.
     */
    RawDataBuilder builder(TEST_DOMAIN, TEST_NAME, 1);
    builder.AppendValue<uint64_t>("dummy", 1); // keep at least one param
    builder.AppendValue("u64arr", std::vector<uint64_t>{1, 2, 3});
    builder.AppendValue("i64arr", std::vector<int64_t>{-1, -2});
    builder.AppendValue("darr", std::vector<double>{1.5, 2.5});
    builder.AppendValue("sarr", std::vector<std::string>{"x", "y"});

    std::vector<uint64_t> u64Vec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<uint64_t>>("u64arr", u64Vec));
    ASSERT_EQ(u64Vec.size(), 3UL);
    std::vector<int64_t> i64Vec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<int64_t>>("i64arr", i64Vec));
    ASSERT_EQ(i64Vec.size(), 2UL);
    std::vector<double> dVec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<double>>("darr", dVec));
    ASSERT_EQ(dVec.size(), 2UL);
    std::vector<std::string> sVec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<std::string>>("sarr", sVec));
    ASSERT_EQ(sVec.size(), 2UL);

    // array requested with a mismatched type
    ASSERT_FALSE(builder.ParseValueByKey<std::vector<std::string>>("u64arr", sVec));
    ASSERT_FALSE(builder.ParseValueByKey<std::vector<double>>("sarr", dVec));
    // scalar requested for an array key
    ASSERT_FALSE(builder.ParseValueByKey<uint64_t>("u64arr", u64Vec[0]));

    auto rawData = builder.Build();
    ASSERT_NE(rawData, nullptr);
    DecodedEvent event(rawData->GetData(), rawData->GetDataLength());
    ASSERT_TRUE(event.IsValid());
    std::string json = event.AsJsonStr();
    ASSERT_NE(json.find("u64arr"), std::string::npos);
    ASSERT_NE(json.find("i64arr"), std::string::npos);
    ASSERT_NE(json.find("darr"), std::string::npos);
    ASSERT_NE(json.find("sarr"), std::string::npos);
}

/**
 * @tc.name: BuilderAsJsonTraceTest001
 * @tc.desc: Test DecodedEvent AsJsonStr with trace info and scalar params of every type
 * @tc.type: FUNC
 */
HWTEST_F(RawDataBuilderExtTest, BuilderAsJsonTraceTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. build an event carrying trace info and scalar params.
     * @tc.steps: step2. decode it back to a json string.
     * @tc.expected: the json contains base info, trace keys and every param key.
     */
    RawDataBuilder builder(TEST_DOMAIN, TEST_NAME, 1);
    builder.AppendTraceInfo(31, 32, 33, 34);
    builder.AppendValue<uint64_t>("num", 5);
    builder.AppendValue<int64_t>("neg", -6);
    builder.AppendValue<bool>("flag", true);
    builder.AppendValue<double>("dbl", 2.25);
    builder.AppendValue<std::string>("str", "txt");
    builder.AppendValue("all", std::vector<int64_t>{7, 8, 9});

    auto rawData = builder.Build();
    ASSERT_NE(rawData, nullptr);
    DecodedEvent event(rawData->GetData(), rawData->GetDataLength());
    ASSERT_TRUE(event.IsValid());
    std::string json = event.AsJsonStr();
    ASSERT_NE(json.find("domain_"), std::string::npos);
    ASSERT_NE(json.find("traceid_"), std::string::npos);
    ASSERT_NE(json.find("num"), std::string::npos);
    ASSERT_NE(json.find("neg"), std::string::npos);
    ASSERT_NE(json.find("flag"), std::string::npos);
    ASSERT_NE(json.find("dbl"), std::string::npos);
    ASSERT_NE(json.find("txt"), std::string::npos);
    ASSERT_NE(json.find("all"), std::string::npos);
    ASSERT_EQ(event.GetAllCustomizedValues().size(), 6UL);
}

/**
 * @tc.name: BuilderAllArrayTypesTest001
 * @tc.desc: Test appending arrays of every supported element type
 * @tc.type: FUNC
 */
HWTEST_F(RawDataBuilderExtTest, BuilderAllArrayTypesTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. append arrays of float, bool and all width integer types.
     * @tc.steps: step2. parse them back with the canonical array types and dump json.
     * @tc.expected: every array type is encoded and decoded without loss.
     */
    RawDataBuilder builder(TEST_DOMAIN, TEST_NAME, 1);
    builder.AppendValue("farr", std::vector<float>{1.5f, 2.5f});
    builder.AppendValue("barr", std::vector<bool>{true, false});
    builder.AppendValue("i8arr", std::vector<int8_t>{-1, 2});
    builder.AppendValue("u8arr", std::vector<uint8_t>{1, 2});
    builder.AppendValue("i16arr", std::vector<int16_t>{-3, 4});
    builder.AppendValue("u16arr", std::vector<uint16_t>{3, 4});
    builder.AppendValue("i32arr", std::vector<int32_t>{-5, 6});
    builder.AppendValue("u32arr", std::vector<uint32_t>{5, 6});

    std::vector<double> dVec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<double>>("farr", dVec));
    ASSERT_EQ(dVec.size(), 2UL);
    std::vector<int64_t> iVec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<int64_t>>("i8arr", iVec));
    ASSERT_EQ(iVec.size(), 2UL);
    std::vector<int64_t> boolVec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<int64_t>>("barr", boolVec));
    ASSERT_EQ(boolVec.size(), 2UL);
    std::vector<int64_t> i16Vec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<int64_t>>("i16arr", i16Vec));
    ASSERT_EQ(i16Vec.size(), 2UL);
    std::vector<int64_t> i32Vec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<int64_t>>("i32arr", i32Vec));
    ASSERT_EQ(i32Vec.size(), 2UL);
    std::vector<uint64_t> uVec;
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<uint64_t>>("u8arr", uVec));
    ASSERT_EQ(uVec.size(), 2UL);
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<uint64_t>>("u16arr", uVec));
    ASSERT_TRUE(builder.ParseValueByKey<std::vector<uint64_t>>("u32arr", uVec));
    // arrays of unsupported element types cannot be parsed back
    std::vector<float> fOut;
    ASSERT_FALSE(builder.ParseValueByKey<std::vector<float>>("farr", fOut));

    auto rawData = builder.Build();
    ASSERT_NE(rawData, nullptr);
    DecodedEvent event(rawData->GetData(), rawData->GetDataLength());
    ASSERT_TRUE(event.IsValid());
    std::string json = event.AsJsonStr();
    ASSERT_NE(json.find("farr"), std::string::npos);
    ASSERT_NE(json.find("barr"), std::string::npos);
    ASSERT_NE(json.find("u32arr"), std::string::npos);
}

/**
 * @tc.name: BuilderBaseInfoTypedAppendTest001
 * @tc.desc: Test appending base info keys with values of various types
 * @tc.type: FUNC
 */
HWTEST_F(RawDataBuilderExtTest, BuilderBaseInfoTypedAppendTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. append every base info key with string, integer and double values.
     * @tc.steps: step2. append a domain value through the generic interface.
     * @tc.expected: matched types update the header and mismatched types are ignored.
     */
    const std::vector<std::string> baseKeys = {"domain_", "name_", "type_", "time_", "tz_", "id_", "pid_",
        "tid_", "uid_", "log_", "traceid_", "spanid_", "pspanid_", "trace_flag_"};
    for (const auto& key : baseKeys) {
        RawDataBuilder builder(TEST_DOMAIN, TEST_NAME, 1);
        builder.AppendValue<std::string>(key, "str");
        builder.AppendValue<uint64_t>(key, 1);
        builder.AppendValue<int64_t>(key, 1);
        builder.AppendValue<double>(key, 1.0);
        builder.AppendValue<std::vector<int64_t>>(key, std::vector<int64_t>{1});
        builder.AppendValue(key, "str");
        auto rawData = builder.Build();
        ASSERT_NE(rawData, nullptr);
    }
    // the generic domain append keeps the header domain up to date
    RawDataBuilder builder(TEST_DOMAIN, TEST_NAME, 1);
    builder.AppendValue("domain_", std::string("NEWDOMAIN"));
    ASSERT_EQ(builder.GetDomain(), "NEWDOMAIN");
}
} // namespace HiviewDFX
} // namespace OHOS
