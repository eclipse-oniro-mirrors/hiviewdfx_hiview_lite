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
#include "memory_util_test.h"

#include "memory_util.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

void MemoryUtilTest::SetUpTestCase()
{
}

void MemoryUtilTest::TearDownTestCase()
{
}

void MemoryUtilTest::SetUp()
{
}

void MemoryUtilTest::TearDown()
{
}

/**
 * @tc.name: MemoryUtilDisableTest001
 * @tc.desc: Test thread cache and delay free switch of MemoryUtil
 * @tc.type: FUNC
 */
HWTEST_F(MemoryUtilTest, MemoryUtilDisableTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. disable thread cache and delay free for current thread.
     * @tc.expected: both calls succeed without jemalloc dfx interface.
     */
    // small侧未定义USE_JEMALLOC_DFX_INTF，两个开关恒返回E_MEM_OK（见memory_util.cpp）
    ASSERT_EQ(MemoryUtil::DisableThreadCache(), MemoryUtil::E_MEM_OK);
    ASSERT_EQ(MemoryUtil::DisableDelayFree(), MemoryUtil::E_MEM_OK);
}

/**
 * @tc.name: MemoryUtilDisableTest002
 * @tc.desc: Test that repeated disable calls keep succeeding
 * @tc.type: FUNC
 */
HWTEST_F(MemoryUtilTest, MemoryUtilDisableTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. call the disable interfaces repeatedly.
     * @tc.expected: repeated calls are idempotent and succeed.
     */
    for (int i = 0; i < 3; i++) { // 3: repeat count
        ASSERT_EQ(MemoryUtil::DisableThreadCache(), MemoryUtil::E_MEM_OK);
        ASSERT_EQ(MemoryUtil::DisableDelayFree(), MemoryUtil::E_MEM_OK);
    }
}
