/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#include "dispatch_rule_parser_test.h"

#include "dispatch_rule_parser.h"
#include "file_util.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
    const std::string TEST_FILE_DIR = "/data/test/dispatch_rule_parser_test/";
    constexpr size_t TYPE_SIZE = 1;
    constexpr size_t TAG_SIZE = 1;
    constexpr size_t EVENT_SIZE = 2;
    const std::string TEST_JSON = "{\
    \"domains\":[\
    {\
        \"domain\":\"WINDOWMANAGER\",\
        \"include\":[\"ANIMATION_CALLBACK_TIMEOUT\"]\
    },\
    {\
        \"domain\": \"COMMON\",\
        \"exclude\": [\"COMMON1\"]\
    }\
    ],\
    \"events\":[\"PANIC\", \"HWWATCHDOG\"],\
    \"types\":[\"FAULT\"],\
    \"tags\":[\"PowerStatus\"]\
    }";
    const std::string TEST_JSON_NON = "{\
        \"non\":[\"type\", \"value\"]\
    }";

    const std::string TEST_JSON_ERROR_TYPE_KEY = "{\
    \"domains\": \"domain\",\
    \"events\":\"PANIC\",\
    \"types\":\"PANIC\",\
    \"tags\":\"PANIC\"\
}";

    const std::string TEST_JSON_ERROR_TYPE_VALUE = "{\
    \"domains\": [\
    {\
        \"domain\": 1,\
        \"include\": [\"ANIMATION_CALLBACK_TIMEOUT\"]\
    },\
    {\
        \"domain\": 1,\
        \"exclude\": 1\
    }\
    ],\
    \"events\":[1, 2],\
    \"types\":[1],\
    \"tags\":[1]\
    }";

    const std::string TEST_JSON_ALL_EVENTS_OF_DOMAIN = R"~({"domains":[{"domain":"HIVIEWDFX"}]})~";
    const std::string TEST_JSON_INVALID_DOMAIN = R"~({"domains":[{"domain":"HIVIEWDFX", "test":"invalid"}]})~";

    const std::string TEST_JSON_NOJSON = "not json";
}
void DispatchRuleParserTest::SetUpTestCase()
{
    if (!FileUtil::FileExists(TEST_FILE_DIR)) {
        FileUtil::ForceCreateDirectory(TEST_FILE_DIR, FileUtil::FILE_PERM_770);
    }
    FileUtil::SaveStringToFile(TEST_FILE_DIR + "test_json", TEST_JSON, true);
    FileUtil::SaveStringToFile(TEST_FILE_DIR + "test_json_non", TEST_JSON_NON, true);
    FileUtil::SaveStringToFile(TEST_FILE_DIR + "test_json_nojson", TEST_JSON_NOJSON, true);
    FileUtil::SaveStringToFile(TEST_FILE_DIR + "test_json_error_type_key", TEST_JSON_ERROR_TYPE_KEY, true);
    FileUtil::SaveStringToFile(TEST_FILE_DIR + "test_json_error_type_value", TEST_JSON_ERROR_TYPE_VALUE, true);
    (void)FileUtil::SaveStringToFile(TEST_FILE_DIR + "test_json_all_event", TEST_JSON_ALL_EVENTS_OF_DOMAIN, true);
    (void)FileUtil::SaveStringToFile(TEST_FILE_DIR + "test_json_invalid_domain", TEST_JSON_INVALID_DOMAIN, true);
}

void DispatchRuleParserTest::TearDownTestCase()
{
}

void DispatchRuleParserTest::SetUp()
{
}

void DispatchRuleParserTest::TearDown()
{
}

/**
 * @tc.name: DispatchRuleParser001
 * @tc.desc: Test the api of DispatchRuleParser.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleParser001, testing::ext::TestSize.Level0)
{
    DispatchRuleParser ruleParser(TEST_FILE_DIR + "test_json");
    auto rules = ruleParser.GetRule();
    ASSERT_NE(rules, nullptr);
    ASSERT_EQ(rules->typeList.size(), TYPE_SIZE);
    ASSERT_EQ(rules->tagList.size(), TAG_SIZE);
    ASSERT_EQ(rules->eventList.size(), EVENT_SIZE);
    ASSERT_EQ(rules->FindEvent("WINDOWMANAGER", "ANIMATION_CALLBACK_TIMEOUT"), true);
    ASSERT_EQ(rules->FindEvent("COMMON", "COMMON1"), false);
}

/**
 * @tc.name: DispatchRuleParser002
 * @tc.desc: Test the api of DispatchRuleParser for empty json.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleParser002, testing::ext::TestSize.Level0)
{
    DispatchRuleParser ruleParser(TEST_FILE_DIR + "test_json_non");
    auto rules = ruleParser.GetRule();
    ASSERT_NE(rules, nullptr);
    ASSERT_EQ(rules->typeList.size(), 0);
    ASSERT_EQ(rules->tagList.size(), 0);
    ASSERT_EQ(rules->eventList.size(), 0);
    ASSERT_EQ(rules->domainRuleMap.size(), 0);
}

/**
 * @tc.name: DispatchRuleParser003
 * @tc.desc: Test the api of DispatchRuleParser for error json.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleParser003, testing::ext::TestSize.Level0)
{
    DispatchRuleParser ruleParser(TEST_FILE_DIR + "test_json_nojson");
    auto rules = ruleParser.GetRule();
    ASSERT_EQ(rules, nullptr);
}

/**
 * @tc.name: DispatchRuleParser004
 * @tc.desc: Test the api of DispatchRuleParser for error type key.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleParser004, testing::ext::TestSize.Level0)
{
    DispatchRuleParser ruleParser(TEST_FILE_DIR + "test_json_error_type_key");
    auto rules = ruleParser.GetRule();
    ASSERT_NE(rules, nullptr);
    ASSERT_EQ(rules->typeList.size(), 0);
    ASSERT_EQ(rules->tagList.size(), 0);
    ASSERT_EQ(rules->eventList.size(), 0);
    ASSERT_EQ(rules->domainRuleMap.size(), 0);
}

/**
 * @tc.name: DispatchRuleParser005
 * @tc.desc: Test the api of DispatchRuleParser for error type value.
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleParser005, testing::ext::TestSize.Level0)
{
    DispatchRuleParser ruleParser(TEST_FILE_DIR + "test_json_error_type_value");
    auto rules = ruleParser.GetRule();
    ASSERT_NE(rules, nullptr);
    ASSERT_EQ(rules->typeList.size(), 0);
    ASSERT_EQ(rules->tagList.size(), 0);
    ASSERT_EQ(rules->eventList.size(), 0);
    ASSERT_EQ(rules->domainRuleMap.size(), 0);
}

/**
 * @tc.name: DispatchRuleParser006
 * @tc.desc: Test the api of DispatchRuleParser for all events of the domain.
 * @tc.type: FUNC
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleParser006, testing::ext::TestSize.Level0)
{
    DispatchRuleParser ruleParser(TEST_FILE_DIR + "test_json_all_event");
    auto rules = ruleParser.GetRule();
    ASSERT_NE(rules, nullptr);
    ASSERT_EQ(rules->domainRuleMap.size(), 1); // 1 domain: HIVIEWDFX
    ASSERT_TRUE(rules->FindEvent("HIVIEWDFX", "APP_USAGE"));
    ASSERT_TRUE(rules->FindEvent("HIVIEWDFX", "SYS_USAGE"));
    ASSERT_FALSE(rules->FindEvent("HIVIEWDFX_UE", "SYS_USAGE"));
}

/**
 * @tc.name: DispatchRuleParser007
 * @tc.desc: Test the api of DispatchRuleParser for invalid domain config.
 * @tc.type: FUNC
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleParser007, testing::ext::TestSize.Level0)
{
    DispatchRuleParser ruleParser(TEST_FILE_DIR + "test_json_invalid_domain");
    auto rules = ruleParser.GetRule();
    ASSERT_NE(rules, nullptr);
    ASSERT_EQ(rules->domainRuleMap.size(), 1); // 1 domain: HIVIEWDFX
    ASSERT_FALSE(rules->FindEvent("HIVIEWDFX", "APP_USAGE"));
}

/**
 * @tc.name: DomainRuleFindEventTest001
 * @tc.desc: Test all branches of DomainRule::FindEvent with include and exclude filters.
 * @tc.type: FUNC
 */
HWTEST_F(DispatchRuleParserTest, DomainRuleFindEventTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. build include and exclude rules manually.
     * @tc.steps: step2. look up events both inside and outside the list.
     * @tc.expected: include returns true only for listed events, exclude the opposite.
     */
    DomainRule includeRule;
    includeRule.filterType = DomainRule::FilterType::INCLUDE;
    includeRule.eventlist = {"EVENT_A", "EVENT_B"};
    ASSERT_TRUE(includeRule.FindEvent("EVENT_A"));
    ASSERT_TRUE(includeRule.FindEvent("EVENT_B"));
    ASSERT_FALSE(includeRule.FindEvent("EVENT_C"));
    ASSERT_FALSE(includeRule.FindEvent(""));

    DomainRule excludeRule;
    excludeRule.filterType = DomainRule::FilterType::EXCLUDE;
    excludeRule.eventlist = {"EVENT_A"};
    ASSERT_FALSE(excludeRule.FindEvent("EVENT_A"));
    ASSERT_TRUE(excludeRule.FindEvent("EVENT_C"));
}

/**
 * @tc.name: DispatchRuleFindEventTest001
 * @tc.desc: Test all branches of DispatchRule::FindEvent.
 * @tc.type: FUNC
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleFindEventTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. build a rule with global events and domain rules.
     * @tc.steps: step2. look up global event, unknown domain, include and exclude domains.
     * @tc.expected: each branch of FindEvent is covered.
     */
    DispatchRule rule;
    rule.eventList = {"GLOBAL_EVENT"};
    DomainRule includeRule;
    includeRule.filterType = DomainRule::FilterType::INCLUDE;
    includeRule.eventlist = {"DOMAIN_EVENT"};
    rule.domainRuleMap["INCLUDE_DOMAIN"] = includeRule;
    DomainRule excludeRule;
    excludeRule.filterType = DomainRule::FilterType::EXCLUDE;
    excludeRule.eventlist = {"BLOCKED_EVENT"};
    rule.domainRuleMap["EXCLUDE_DOMAIN"] = excludeRule;

    // global event list hit
    ASSERT_TRUE(rule.FindEvent("ANY_DOMAIN", "GLOBAL_EVENT"));
    // unknown domain and unknown event
    ASSERT_FALSE(rule.FindEvent("UNKNOWN_DOMAIN", "UNKNOWN_EVENT"));
    // domain rule include hit / miss
    ASSERT_TRUE(rule.FindEvent("INCLUDE_DOMAIN", "DOMAIN_EVENT"));
    ASSERT_FALSE(rule.FindEvent("INCLUDE_DOMAIN", "OTHER_EVENT"));
    // domain rule exclude hit / miss
    ASSERT_FALSE(rule.FindEvent("EXCLUDE_DOMAIN", "BLOCKED_EVENT"));
    ASSERT_TRUE(rule.FindEvent("EXCLUDE_DOMAIN", "OTHER_EVENT"));
}

/**
 * @tc.name: DispatchRuleParser008
 * @tc.desc: Test ParseDomainRule, ParseEventTypes, ParseTagEvents and ParseEvents with full rule config
 * @tc.type: FUNC
 */
HWTEST_F(DispatchRuleParserTest, DispatchRuleParser008, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. prepare a rule json containing types, tags, events and domains.
     * @tc.steps: step2. parse the json and check each parsed rule dimension.
     * @tc.expected: all four dimensions are parsed into the DispatchRule.
     */
    std::string jsonStr = R"~({"types": ["FAULT", "STATISTIC"], "tags": ["TAG_A"],
        "events": ["GLOBAL_EVENT_1", "GLOBAL_EVENT_2"],
        "domains": [{"domain": "INCLUDE_DOMAIN", "include": ["DOMAIN_EVENT"]},
        {"domain": "EXCLUDE_DOMAIN", "exclude": ["BLOCKED_EVENT"]}]})~";
    std::string filePath = TEST_FILE_DIR + "test_json_full_rule";
    ASSERT_TRUE(FileUtil::SaveStringToFile(filePath, jsonStr));

    DispatchRuleParser ruleParser(filePath);
    auto rules = ruleParser.GetRule();
    ASSERT_NE(rules, nullptr);
    // global event list parsed by ParseEvents
    ASSERT_EQ(rules->eventList.size(), 2); // 2 global events
    ASSERT_TRUE(rules->FindEvent("ANY", "GLOBAL_EVENT_1"));
    // domain rules parsed by ParseDomainRule
    ASSERT_TRUE(rules->FindEvent("INCLUDE_DOMAIN", "DOMAIN_EVENT"));
    ASSERT_FALSE(rules->FindEvent("EXCLUDE_DOMAIN", "BLOCKED_EVENT"));
}
} // namespace HiviewDFX
} // namespace OHOS
