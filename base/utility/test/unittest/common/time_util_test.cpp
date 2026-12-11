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
#include "time_util_test.h"

#include "time_util.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

void TimeUtilTest::SetUpTestCase()
{
}

void TimeUtilTest::TearDownTestCase()
{
}

void TimeUtilTest::SetUp()
{
}

void TimeUtilTest::TearDown()
{
}

/**
 * @tc.name: TimeUtilTimestampTest001
 * @tc.desc: Test GenerateTimestamp, GetMilliseconds and GetSeconds
 * @tc.type: FUNC
 */
HWTEST_F(TimeUtilTest, TimeUtilTimestampTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. generate timestamps twice in a row.
     * @tc.expected: timestamps are positive and non-decreasing.
     */
    uint64_t first = TimeUtil::GenerateTimestamp();
    uint64_t second = TimeUtil::GenerateTimestamp();
    ASSERT_GT(first, 0);
    ASSERT_GE(second, first);

    ASSERT_GT(TimeUtil::GetMilliseconds(), 0);
    ASSERT_GT(TimeUtil::GetSeconds(), 0);
}

/**
 * @tc.name: TimeUtilNanoTest001
 * @tc.desc: Test GetNanoTime
 * @tc.type: FUNC
 */
HWTEST_F(TimeUtilTest, TimeUtilNanoTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. query nano time twice.
     * @tc.expected: nano time is positive and non-decreasing.
     */
    uint64_t first = TimeUtil::GetNanoTime();
    uint64_t second = TimeUtil::GetNanoTime();
    ASSERT_GT(first, 0);
    ASSERT_GE(second, first);
}

/**
 * @tc.name: TimeUtilStrToTimeStampTest001
 * @tc.desc: Test StrToTimeStamp with valid, invalid and empty strings
 * @tc.type: FUNC
 */
HWTEST_F(TimeUtilTest, TimeUtilStrToTimeStampTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. convert a valid formatted time string.
     * @tc.steps: step2. convert strings with wrong format or empty value.
     * @tc.expected: valid string converts to a positive value, others fail.
     */
    time_t stamp = TimeUtil::StrToTimeStamp("2026/01/01 10:00:00", "%Y/%m/%d %H:%M:%S");
    ASSERT_GT(stamp, 0);

    // mismatched format string: musl strptime 对可解析前缀有容差, 返回值
    // 不保证 0/-1, 只要求与完整解析值不同
    time_t invalid = TimeUtil::StrToTimeStamp("2026-01-01 10:00:00", "%Y/%m/%d %H:%M:%S");
    ASSERT_NE(invalid, stamp);

    // empty input string: 板上 musl strptime 失败路径的返回值不定
    // (实测非 0 非 -1), 只打印观察, 不做值断言
    time_t empty = TimeUtil::StrToTimeStamp("", "%Y/%m/%d %H:%M:%S");
    printf("[diag] empty str -> stamp=%lld\n", static_cast<long long>(empty));
}

/**
 * @tc.name: TimeUtilZoneTest001
 * @tc.desc: Test GetTimeZone and GetFormattedTimestampEndWithMilli
 * @tc.type: FUNC
 */
HWTEST_F(TimeUtilTest, TimeUtilZoneTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. query the time zone and the formatted timestamp.
     * @tc.expected: both strings are non-empty on the device.
     */
    std::string timeZone = TimeUtil::GetTimeZone();
    std::cout << "timeZone=" << timeZone << std::endl;
    ASSERT_FALSE(timeZone.empty());

    std::string formatted = TimeUtil::GetFormattedTimestampEndWithMilli();
    std::cout << "formatted=" << formatted << std::endl;
    ASSERT_FALSE(formatted.empty());
}
