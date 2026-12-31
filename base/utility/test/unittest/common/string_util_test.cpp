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
    ASSERT_EQ(StringUtil::HideSnInfo(""), "");
}

/**
 * @tc.name: StringUtilSplitStrTest001
 * @tc.desc: Test SplitStr with empty parts, trim and empty separator
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilSplitStrTest001, testing::ext::TestSize.Level3)
{
    std::vector<std::string> strs;
    StringUtil::SplitStr("  a , b ,, c ", ",", strs, false, true);
    ASSERT_EQ(strs.size(), static_cast<size_t>(3));
    ASSERT_EQ(strs[0], "a");
    ASSERT_EQ(strs[1], "b");
    ASSERT_EQ(strs[2], "c");

    StringUtil::SplitStr("a,,b,", ",", strs, true, false);
    ASSERT_EQ(strs.size(), static_cast<size_t>(4));
    ASSERT_EQ(strs[1], "");
    ASSERT_EQ(strs[3], "");

    // empty separator keeps the whole string as one part
    StringUtil::SplitStr("abc", "", strs, false, false);
    ASSERT_EQ(strs.size(), static_cast<size_t>(1));
    ASSERT_EQ(strs[0], "abc");
}

/**
 * @tc.name: StringUtilSplitStrTest002
 * @tc.desc: Test SplitStr with a char delimiter on a long string
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilSplitStrTest002, testing::ext::TestSize.Level3)
{
    std::string origin = "a,b,c,d,e,f,g,h,i,j,";
    auto tokens = StringUtil::SplitStr(origin, ',');
    ASSERT_EQ(tokens.size(), static_cast<size_t>(10));
    ASSERT_EQ(tokens.front(), "a");
    ASSERT_EQ(tokens.back(), "j");

    auto emptyTokens = StringUtil::SplitStr("", ',');
    ASSERT_TRUE(emptyTokens.empty());
}

/**
 * @tc.name: StringUtilStrToIntErrorTest001
 * @tc.desc: Test error branches of StrToInt and StrToInt64
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilStrToIntErrorTest001, testing::ext::TestSize.Level3)
{
    int intValue = 7;
    ASSERT_FALSE(StringUtil::StrToInt("", intValue));
    ASSERT_FALSE(StringUtil::StrToInt("abc", intValue));
    ASSERT_FALSE(StringUtil::StrToInt("12a", intValue));
    ASSERT_FALSE(StringUtil::StrToInt("-", intValue));
    ASSERT_FALSE(StringUtil::StrToInt("99999999999999999999", intValue));
    ASSERT_EQ(intValue, 7);
    ASSERT_EQ(StringUtil::StrToInt(""), -1);

    int64_t int64Value = 7;
    ASSERT_FALSE(StringUtil::StrToInt64("", int64Value));
    ASSERT_FALSE(StringUtil::StrToInt64("abc", int64Value));
    ASSERT_FALSE(StringUtil::StrToInt64("12a", int64Value));
    ASSERT_FALSE(StringUtil::StrToInt64("-", int64Value));
    ASSERT_FALSE(StringUtil::StrToInt64("999999999999999999999999", int64Value));
    ASSERT_EQ(int64Value, 7);
}

/**
 * @tc.name: StringUtilUnescapeTest001
 * @tc.desc: Test UnescapeJsonStringValue for every escape character
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilUnescapeTest001, testing::ext::TestSize.Level3)
{
    std::string escaped = "\\n\\r\\t\\b\\f\\/\\\\\\q";
    std::string unescaped = StringUtil::UnescapeJsonStringValue(escaped);
    ASSERT_EQ(unescaped.size(), static_cast<size_t>(8));
    ASSERT_EQ(unescaped[0], '\n');
    ASSERT_EQ(unescaped[1], '\r');
    ASSERT_EQ(unescaped[2], '\t');
    ASSERT_EQ(unescaped[3], '\b');
    ASSERT_EQ(unescaped[4], '\f');
    ASSERT_EQ(unescaped[5], '/');
    ASSERT_EQ(unescaped[6], '\\');
    ASSERT_EQ(unescaped[7], 'q');

    // a trailing backslash is kept as an escape start
    ASSERT_EQ(StringUtil::UnescapeJsonStringValue("tail\\"), "tail");
}

/**
 * @tc.name: StringUtilFormatCmdLineTest001
 * @tc.desc: Test FormatCmdLine with an embedded zero byte and legal characters
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilFormatCmdLineTest001, testing::ext::TestSize.Level3)
{
    std::string cmdLine("/a/proc\0rest", 12);
    ASSERT_EQ(StringUtil::FormatCmdLine(cmdLine), "proc");

    std::string processName = "/vendor/bin/hiview.1-2_3";
    StringUtil::FormatProcessName(processName);
    ASSERT_EQ(processName, "hiview.1-2_3");
}

/**
 * @tc.name: StringUtilIsValidRegexTest001
 * @tc.desc: Test IsValidRegex with empty, valid and invalid expressions
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilIsValidRegexTest001, testing::ext::TestSize.Level3)
{
    ASSERT_TRUE(StringUtil::IsValidRegex(""));
    ASSERT_TRUE(StringUtil::IsValidRegex("[a-z]+"));
    ASSERT_FALSE(StringUtil::IsValidRegex("[a-z]+("));
}

/**
 * @tc.name: StringUtilPathTraversalTailTest001
 * @tc.desc: Test ContainsPathTraversal when the path ends with two dots
 * @tc.type: FUNC
 */
HWTEST_F(StringUtilTest, StringUtilPathTraversalTailTest001, testing::ext::TestSize.Level3)
{
    ASSERT_TRUE(StringUtil::ContainsPathTraversal("a/b/.."));
    ASSERT_TRUE(StringUtil::ContainsPathTraversal(".."));
    ASSERT_FALSE(StringUtil::ContainsPathTraversal("a/b/c"));
}
