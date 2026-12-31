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
#include "param_value_test.h"

#include "param_value.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

void ParamValueTest::SetUpTestCase()
{
}

void ParamValueTest::TearDownTestCase()
{
}

void ParamValueTest::SetUp()
{
}

void ParamValueTest::TearDown()
{
}

/**
 * @tc.name: ParamValueNumberTest001
 * @tc.desc: Test uint8/uint16/uint32/uint64 constructors, type checks and getters
 * @tc.type: FUNC
 */
HWTEST_F(ParamValueTest, ParamValueNumberTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. construct ParamValue with each unsigned number type.
     * @tc.steps: step2. check the type flag and read the value back.
     * @tc.expected: each constructor sets its own type and value.
     */
    ParamValue u8Param(static_cast<uint8_t>(8)); // 8: test uint8 value
    ASSERT_TRUE(u8Param.IsUint8());
    ASSERT_FALSE(u8Param.IsUint16());
    ASSERT_EQ(u8Param.GetUint8(), 8);
    ASSERT_EQ(u8Param.GetType(), 0); // 0: TYPE_UINT8

    ParamValue u16Param(static_cast<uint16_t>(16)); // 16: test uint16 value
    ASSERT_TRUE(u16Param.IsUint16());
    ASSERT_EQ(u16Param.GetUint16(), 16);

    ParamValue u32Param(static_cast<uint32_t>(32)); // 32: test uint32 value
    ASSERT_TRUE(u32Param.IsUint32());
    ASSERT_EQ(u32Param.GetUint32(), 32);

    ParamValue u64Param(static_cast<uint64_t>(64)); // 64: test uint64 value
    ASSERT_TRUE(u64Param.IsUint64());
    ASSERT_EQ(u64Param.GetUint64(), 64);
}

/**
 * @tc.name: ParamValueStringTest001
 * @tc.desc: Test string and vector constructors, type checks and getters
 * @tc.type: FUNC
 */
HWTEST_F(ParamValueTest, ParamValueStringTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. construct ParamValue with a string.
     * @tc.steps: step2. construct ParamValue with unsigned and string vectors.
     * @tc.expected: type flags and values round trip for each form.
     */
    ParamValue strParam("param_value");
    ASSERT_TRUE(strParam.IsString());
    ASSERT_FALSE(strParam.IsUint8());
    ASSERT_EQ(strParam.GetString(), "param_value");

    std::vector<uint32_t> u32Vec = {1, 2, 3}; // 3 items
    ParamValue u32VecParam(u32Vec);
    ASSERT_TRUE(u32VecParam.IsUint32Vec());
    ASSERT_EQ(u32VecParam.GetUint32Vec(), u32Vec);

    std::vector<std::string> strVec = {"a", "b"}; // 2 items
    ParamValue strVecParam(strVec);
    ASSERT_TRUE(strVecParam.IsStringVec());
    ASSERT_EQ(strVecParam.GetStringVec(), strVec);
}

/**
 * @tc.name: ParamValueDefaultTest001
 * @tc.desc: Test the default constructor of ParamValue
 * @tc.type: FUNC
 */
HWTEST_F(ParamValueTest, ParamValueDefaultTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. construct ParamValue without a value.
     * @tc.expected: the default type is uint8 and the value is zero.
     */
    ParamValue defaultParam;
    ASSERT_TRUE(defaultParam.IsUint8());
    ASSERT_EQ(defaultParam.GetUint8(), DEFAULT_UINT8);
    ASSERT_EQ(defaultParam.GetUint8(), 0);
}
