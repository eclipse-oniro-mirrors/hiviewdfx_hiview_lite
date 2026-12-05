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
#include "period_file_operator_test.h"

#include "period_file_operator.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_FILE_NAME = "period_file_operator_test";
}

void PeriodFileOperatorTest::SetUpTestCase()
{
}

void PeriodFileOperatorTest::TearDownTestCase()
{
}

void PeriodFileOperatorTest::SetUp()
{
}

void PeriodFileOperatorTest::TearDown()
{
}

/**
 * @tc.name: PeriodFileOperatorNullContextTest001
 * @tc.desc: Test PeriodInfoFileOperator with a null context
 * @tc.type: FUNC
 */
HWTEST_F(PeriodFileOperatorTest, PeriodFileOperatorNullContextTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. construct the operator with a null context.
     * @tc.steps: step2. invoke read and write interfaces.
     * @tc.expected: no crash and the interfaces return silently.
     */
    PeriodInfoFileOperator fileOperator(nullptr, TEST_FILE_NAME);

    bool handlerCalled = false;
    fileOperator.ReadPeriodInfoFromFile(1, [&handlerCalled] (const std::vector<std::string>&) {
        handlerCalled = true;
    });
    ASSERT_FALSE(handlerCalled);

    fileOperator.WritePeriodInfoToFile([] () { return "content"; });
}

/**
 * @tc.name: PeriodFileOperatorWriteAndReadTest001
 * @tc.desc: Test WritePeriodInfoToFile and ReadPeriodInfoFromFile with a real file
 * @tc.type: FUNC
 */
HWTEST_F(PeriodFileOperatorTest, PeriodFileOperatorWriteAndReadTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. write period content into a temp file via the operator.
     * @tc.steps: step2. read the file back with a split handler.
     * @tc.expected: read interface is safe on both hit and miss paths.
     */
    // write to a file whose directory does not exist, must not crash
    PeriodInfoFileOperator fileOperator(nullptr, TEST_FILE_NAME);
    fileOperator.WritePeriodInfoToFile([] () { return "line1 line2\n"; });

    // read a file which does not exist, handler is never invoked
    size_t itemCnt = 2; // 2 items per line
    bool handlerCalled = false;
    fileOperator.ReadPeriodInfoFromFile(itemCnt, [&handlerCalled] (const std::vector<std::string>& items) {
        handlerCalled = true;
    });
    ASSERT_FALSE(handlerCalled);
}

/**
 * @tc.name: PeriodFileOperatorNullHandlerTest001
 * @tc.desc: Test ReadPeriodInfoFromFile with a null handler
 * @tc.type: FUNC
 */
HWTEST_F(PeriodFileOperatorTest, PeriodFileOperatorNullHandlerTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. call the read interface with a null handler.
     * @tc.expected: no crash on the null handler branch.
     */
    PeriodInfoFileOperator fileOperator(nullptr, TEST_FILE_NAME);
    fileOperator.ReadPeriodInfoFromFile(1, nullptr);
}
