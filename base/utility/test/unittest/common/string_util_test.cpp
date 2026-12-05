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
#include "string_util_test.h"

#include "string_util.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

void StringUtilTest::SetUpTestCase()
{
}

void StringUtilTest::TearDownTestCase()
{
}

void StringUtilTest::SetUp()
{
}

void StringUtilTest::TearDown()
{
}

/**
 * @tc.name: StringUtilPrefixTest001
 * @tc.desc: Test StartWith and EndWith with hit, miss and empty inputs
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilPrefixTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. check prefix and suffix matching.
     * @tc.expected: hit and miss branches plus empty sub are covered.
     */
    ASSERT_TRUE(StringUtil::StartWith("hiview_process", "hiview"));
    ASSERT_FALSE(StringUtil::StartWith("hiview_process", "process"));
    ASSERT_FALSE(StringUtil::StartWith("hiview_process", "iview"));

    ASSERT_TRUE(StringUtil::EndWith("hiview.log", ".log"));
    ASSERT_FALSE(StringUtil::EndWith("hiview.log", ".txt"));
    ASSERT_FALSE(StringUtil::EndWith("hiview.log", "log.txt"));

    // empty sub matches any string
    ASSERT_TRUE(StringUtil::StartWith("hiview", ""));
    ASSERT_TRUE(StringUtil::EndWith("hiview", ""));
}

/**
 * @tc.name: StringUtilTrimTest001
 * @tc.desc: Test TrimStr with default and custom trim characters
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilTrimTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. trim spaces at both ends.
     * @tc.steps: step2. trim a custom character and a fully trimmed string.
     * @tc.expected: trimmed characters are removed from both ends only.
     */
    ASSERT_EQ(StringUtil::TrimStr("  hiview  "), "hiview");
    ASSERT_EQ(StringUtil::TrimStr("hiview"), "hiview");
    ASSERT_EQ(StringUtil::TrimStr("    "), "");

    ASSERT_EQ(StringUtil::TrimStr("##hiview##", '#'), "hiview");
    ASSERT_EQ(StringUtil::TrimStr("inner space kept", ' '), "inner space kept");
}

/**
 * @tc.name: StringUtilPathTraversalTest001
 * @tc.desc: Test ContainsPathTraversal with traversal and normal paths
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilPathTraversalTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. check paths containing traversal patterns.
     * @tc.steps: step2. check normal and empty paths.
     * @tc.expected: traversal patterns are detected, normal paths pass.
     */
    ASSERT_TRUE(StringUtil::ContainsPathTraversal("/data/test/../../etc/passwd"));
    ASSERT_TRUE(StringUtil::ContainsPathTraversal("a/b\\..\\c"));
    ASSERT_TRUE(StringUtil::ContainsPathTraversal("../start_with_dot"));

    ASSERT_FALSE(StringUtil::ContainsPathTraversal("/data/log/hiview"));
    ASSERT_FALSE(StringUtil::ContainsPathTraversal("a..b.txt"));
    ASSERT_FALSE(StringUtil::ContainsPathTraversal(""));
}

/**
 * @tc.name: StringUtilFormatTest001
 * @tc.desc: Test FormatCmdLine and FormatProcessName
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilFormatTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. format a full command line to the binary name.
     * @tc.steps: step2. format a process name with invalid characters.
     * @tc.expected: path prefix is removed and invalid chars become '_'.
     */
    ASSERT_EQ(StringUtil::FormatCmdLine("/system/bin/hiview"), "hiview");
    ASSERT_EQ(StringUtil::FormatCmdLine("hiview"), "hiview");
    ASSERT_EQ(StringUtil::FormatCmdLine(""), "");

    std::string processName = "/vendor/bin/my proc@name";
    StringUtil::FormatProcessName(processName);
    ASSERT_EQ(processName, "my_proc_name");
}

/**
 * @tc.name: StringUtilHideTest001
 * @tc.desc: Test HideStrInfo and HideSnInfo
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilHideTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. hide a short string and a long string.
     * @tc.steps: step2. hide serial number like content.
     * @tc.expected: short string is kept, long string is masked in the middle.
     */
    // length <= 8: kept as is
    ASSERT_EQ(StringUtil::HideStrInfo("short"), "short");
    // length > 8: head 4 chars + mask + tail 4 chars
    ASSERT_EQ(StringUtil::HideStrInfo("123456789012"), "1234****9012");

    // serial number pattern wrapped by underscores is masked
    std::string snStr = "SN_ABCDEFGHIJKLMNOPQRSTUVWXYZ_";
    std::string hidden = StringUtil::HideSnInfo(snStr);
    ASSERT_NE(hidden, snStr);
    ASSERT_TRUE(hidden.find("****") != std::string::npos);
}
