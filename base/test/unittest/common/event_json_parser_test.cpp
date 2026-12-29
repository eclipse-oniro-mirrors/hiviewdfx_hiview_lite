/*
 * Copyright (c) 2023-2026 Huawei Device Co., Ltd.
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
#include "event_json_parser_test.h"

#include "event_json_parser.h"
#include "file_util.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
constexpr char FIRST_TEST_DOMAIN[] = "FIRST_TEST_DOMAIN";
constexpr char FIRST_TEST_NAME[] = "FIRST_TEST_NAME";
constexpr int FIRST_TEST_EVENT_TYPE = 4;
constexpr char SECOND_TEST_DOMAIN[] = "SECOND_TEST_DOMAIN";
constexpr char SECOND_TEST_NAME[] = "SECOND_TEST_NAME";
constexpr int SECOND_TEST_EVENT_TYPE = 1;
constexpr int PRIVACY_LEVEL_SECRET = 1;
constexpr int PRIVACY_LEVEL_SENSITIVE = 2;
constexpr char THIRD_TEST_NAME[] = "THIRD_TEST_NAME";
constexpr char FORTH_TEST_NAME[] = "FORTH_TEST_NAME";

void RenameDefFile(const std::string& srcFileName, const std::string& destFileName)
{
    std::string dir = "/data/service/el1/public/hiview/";
    FileUtil::RenameFile(dir + srcFileName, dir + destFileName);
}

void RemoveConfigVerFile()
{
    FileUtil::RemoveFile("/data/service/el1/public/hiview/unzip_configs/sys_event_def/hiview_config_version");
}

void RestoreDefFile()
{
    FileUtil::CopyFile("/system/etc/hiview/hisysevent.def", "/data/service/el1/public/hiview/hisysevent.def");
    FileUtil::RemoveFile("/data/service/el1/public/hiview/unzip_configs/sys_event_def/hisysevent.def");
    RemoveConfigVerFile();
    FileUtil::RemoveFile("/data/service/el1/public/hiview/hisysevent_normal.def");
    FileUtil::RemoveFile("/data/service/el1/public/hiview/hisysevent_invalid.def");
    FileUtil::RemoveFile("/data/service/el1/public/hiview/hisysevent_update.def");
    FileUtil::RemoveFile("/data/service/el1/public/hiview/hisysevent_more.def");
    FileUtil::RemoveFile("/data/service/el1/public/hiview/hiview_config_version");
}

void PrepareNormalDefFile()
{
    FileUtil::SaveStringToFile("/data/service/el1/public/hiview/hisysevent_normal.def", R"({
    "FIRST_TEST_DOMAIN": {
        "FIRST_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "tag": "FIRST_TEST_CASE",
                "desc": "test",
                "privacy": 1,
                "preserve": false
            },
            "FIRST_TEST_PARAM": {
                "type": "INT32",
                "desc": "param1",
                "privacy": 1
            }
        }
    },
    "SECOND_TEST_DOMAIN": {
        "SECOND_TEST_NAME": {
            "__BASE": {
                "type": "FAULT",
                "level": "CRITICAL",
                "tag": "SECOND_TEST_CASE",
                "desc": "test"
            },
            "SECOND_TEST_PARAM": {
                "type": "INT32",
                "desc": "second_param"
            }
        }
    }
})");
}

void PrepareInvalidDefFile()
{
    FileUtil::SaveStringToFile("/data/service/el1/public/hiview/hisysevent_invalid.def", R"({
    "": {},
    "INVALID_DOMAIN1": "invalid object",
    "INVALID_DOMAIN2": {
        "": {}
    },
    "INVALID_DOMAIN3": {
        "INVALID_NAME": {}
    },
    "INVALID_DOMAIN4": {
        "INVALID_NAME": {
            "__BASE": "invalid object"
        }
    },
    "INVALID_DOMAIN5": {
        "INVALID_NAME": {
            "__BASE": {}
        }
    },
    "INVALID_DOMAIN6": {
        "INVALID_NAME": {
            "__BASE": {
                "type": "INVALID TYPE"
            }
        }
    },
    "INVALID_DOMAIN7": {
        "INVALID_NAME": {
            "__BASE": {
                "type": "BEHAVIOR"
            }
        }
    },
    "INVALID_DOMAIN8": {
        "INVALID_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "tag": "FIRST_TEST_CASE",
                "desc": "test",
                "privacy": 1,
                "preserve": false
            },
            "FIRST_TEST_PARAM": {}
        }
    }
})");
}

void PrepareUpdateDefFile()
{
    FileUtil::SaveStringToFile("/data/service/el1/public/hiview/hisysevent_update.def", R"({
    "FIRST_TEST_DOMAIN": {
        "FIRST_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "tag": "FIRST_TEST_CASE",
                "desc": "test",
                "privacy": 2,
                "preserve": false
            },
            "FIRST_TEST_PARAM": {
                "type": "INT32",
                "desc": "param1"
            }
        }
    },
    "SECOND_TEST_DOMAIN": {
        "SECOND_TEST_NAME": {
            "__BASE": {
                "type": "FAULT",
                "level": "CRITICAL",
                "tag": "SECOND_TEST_CASE",
                "desc": "test"
            },
            "SECOND_TEST_PARAM": {
                "type": "INT32",
                "desc": "second_param"
            }
        }
    },
    "THIRD_TEST_DOMAIN": {
        "THIRD_TEST_NAME": {
            "__BASE": {
                "type": "FAULT",
                "level": "CRITICAL",
                "tag": "SECOND_TEST_CASE",
                "privacy": 1,
                "desc": "test"
            },
            "SECOND_TEST_PARAM": {
                "type": "INT32",
                "desc": "second_param"
            }
        }
    }
})");
}

void PrepareMoreDefFile()
{
    std::string longTag(110, 'T'); // 110: longer than the max tag length
    std::string defStr = R"({
    "MORE_DOMAIN": {
        "NOTAG_NAME": {
            "__BASE": {
                "type": "SECURITY",
                "level": "MINOR"
            }
        },
        "EMPTYTAG_NAME": {
            "__BASE": {
                "type": "STATISTIC",
                "level": "MINOR",
                "tag": ""
            }
        },
        "INTERVAL_NAME": {
            "__BASE": {
                "type": "STATISTIC",
                "level": "MINOR",
                "reportInterval": 30,
                "privacy": 2
            }
        },
        "LONGTAG_NAME": {
            "__BASE": {
                "type": "FAULT",
                "level": "MINOR",
                "tag": ")";
    defStr.append(longTag).append(R"("
            }
        }
    }
})");
    FileUtil::SaveStringToFile("/data/service/el1/public/hiview/hisysevent_more.def", defStr);
}

void PrepareDefFiles()
{
    FileUtil::ForceCreateDirectory("/data/service/el1/public/hiview/");
    FileUtil::SaveStringToFile("/data/service/el1/public/hiview/hiview_config_version", "99999999.9999");
    PrepareNormalDefFile();
    PrepareInvalidDefFile();
    PrepareUpdateDefFile();
    PrepareMoreDefFile();
}
}

void EventJsonParserTest::SetUpTestCase()
{
    PrepareDefFiles();
}

void EventJsonParserTest::TearDownTestCase() {}

void EventJsonParserTest::SetUp()
{
    PrepareDefFiles();
}

void EventJsonParserTest::TearDown()
{
    RestoreDefFile();
}

/**
 * @tc.name: EventJsonParserInitTest001
 * @tc.desc: def file is not initialized
 * @tc.type: FUNC
 */
HWTEST_F(EventJsonParserTest, EventJsonParserInitTest001, testing::ext::TestSize.Level0)
{
    // must be the first test case.
    auto baseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME);
    ASSERT_FALSE(baseInfo.has_value());
}

/**
 * @tc.name: EventJsonParserTest001
 * @tc.desc: use default value if event is not configured in hisysevent def file
 * @tc.type: FUNC
 * @tc.require: issueIAKF5E
 */
HWTEST_F(EventJsonParserTest, EventJsonParserTest001, testing::ext::TestSize.Level0)
{
    RenameDefFile("hisysevent_invalid.def", "hisysevent.def");
    RemoveConfigVerFile();
    EventJsonParser::GetInstance()->ReadDefFile(); // init to read def file

    EventJsonParser::GetInstance()->OnConfigUpdate();

    ASSERT_EQ(EventJsonParser::GetInstance()->GetTagByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME), "");
    ASSERT_EQ(EventJsonParser::GetInstance()->GetTypeByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME),
        INVALID_EVENT_TYPE);
    ASSERT_EQ(EventJsonParser::GetInstance()->GetPreserveByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME), true);
    auto configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME);
    ASSERT_FALSE(configBaseInfo.has_value());
}

/**
 * @tc.name: EventJsonParserTest002
 * @tc.desc: hisysevent def file been updated
 * @tc.type: FUNC
 * @tc.require: IBIY90
 */
HWTEST_F(EventJsonParserTest, EventJsonParserTest002, testing::ext::TestSize.Level0)
{
    // covered chain functions: ParseBaseConfig, DoUnzipFile

    RenameDefFile("hisysevent_normal.def", "hisysevent.def");
    RemoveConfigVerFile();
    EventJsonParser::GetInstance()->ReadDefFile(); // init to read def file

    EventJsonParser::GetInstance()->OnConfigUpdate();

    auto configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME);
    ASSERT_TRUE(configBaseInfo.has_value());
    ASSERT_EQ(configBaseInfo->keyConfig.privacy, PRIVACY_LEVEL_SECRET);

    ASSERT_EQ(EventJsonParser::GetInstance()->GetTagByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME),
        "FIRST_TEST_CASE");
    ASSERT_EQ(EventJsonParser::GetInstance()->GetTypeByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME),
        FIRST_TEST_EVENT_TYPE);
    ASSERT_EQ(EventJsonParser::GetInstance()->GetPreserveByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME), false);
    configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME);
    ASSERT_TRUE(configBaseInfo.has_value());
    ASSERT_FALSE(configBaseInfo->keyConfig.preserve);
    ASSERT_EQ(configBaseInfo->keyConfig.privacy, PRIVACY_LEVEL_SECRET);

    ASSERT_EQ(EventJsonParser::GetInstance()->GetTagByDomainAndName(SECOND_TEST_DOMAIN, SECOND_TEST_NAME),
        "SECOND_TEST_CASE");
    ASSERT_EQ(EventJsonParser::GetInstance()->GetTypeByDomainAndName(SECOND_TEST_DOMAIN, SECOND_TEST_NAME),
        SECOND_TEST_EVENT_TYPE);
    ASSERT_EQ(EventJsonParser::GetInstance()->GetPreserveByDomainAndName(SECOND_TEST_DOMAIN, SECOND_TEST_NAME), true);
    configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(SECOND_TEST_DOMAIN,
        SECOND_TEST_NAME);
    ASSERT_TRUE(configBaseInfo.has_value());
    ASSERT_TRUE(configBaseInfo->keyConfig.preserve);
    ASSERT_EQ(configBaseInfo->keyConfig.privacy, DEFAULT_PRIVACY);

    // valid domain, invalid name
    configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN, "INVALID_NAME");
    ASSERT_FALSE(configBaseInfo.has_value());

    RenameDefFile("hisysevent_update.def", "hisysevent.def");
    RemoveConfigVerFile();
    EventJsonParser::GetInstance()->OnConfigUpdate();

    auto firstEventUpdated = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME);
    ASSERT_TRUE(firstEventUpdated.has_value());
    ASSERT_EQ(firstEventUpdated->keyConfig.privacy, PRIVACY_LEVEL_SENSITIVE);
    auto thirdEventUpdated = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName("THIRD_TEST_DOMAIN",
        "THIRD_TEST_NAME");
    ASSERT_TRUE(thirdEventUpdated.has_value());
    ASSERT_EQ(thirdEventUpdated->keyConfig.privacy, PRIVACY_LEVEL_SECRET);
}

/**
 * @tc.name: EventJsonParserQueryApiTest001
 * @tc.desc: Test tag/type/level/preserve query interfaces with normal def
 * @tc.type: FUNC
 */
HWTEST_F(EventJsonParserTest, EventJsonParserQueryApiTest001, testing::ext::TestSize.Level3)
{
    RenameDefFile("hisysevent_normal.def", "hisysevent.def");
    RemoveConfigVerFile();
    EventJsonParser::GetInstance()->ReadDefFile();

    ASSERT_EQ(EventJsonParser::GetInstance()->GetTagByDomainAndName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME), "FIRST_TEST_CASE");
    ASSERT_EQ(EventJsonParser::GetInstance()->GetTypeByDomainAndName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME), FIRST_TEST_EVENT_TYPE);
    ASSERT_EQ(EventJsonParser::GetInstance()->GetPreserveByDomainAndName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME), false);
    auto configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(
        FIRST_TEST_DOMAIN, FIRST_TEST_NAME);
    ASSERT_TRUE(configBaseInfo.has_value());
    // not-defined domain returns default value
    ASSERT_EQ(EventJsonParser::GetInstance()->GetTagByDomainAndName("NOT_DEF_DOMAIN",
        "NOT_DEF_NAME"), "");
    ASSERT_EQ(EventJsonParser::GetInstance()->GetPreserveByDomainAndName("NOT_DEF_DOMAIN",
        "NOT_DEF_NAME"), true);
    ASSERT_FALSE(EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName("NOT_DEF_DOMAIN",
        "NOT_DEF_NAME").has_value());
}

/**
 * @tc.name: EventJsonParserTagBranchTest001
 * @tc.desc: Test tag, report interval and privacy branches of the def file parser
 * @tc.type: FUNC
 */
HWTEST_F(EventJsonParserTest, EventJsonParserTagBranchTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. load a def file whose events miss, empty or overflow the tag.
     * @tc.steps: step2. load an event with report interval and privacy values.
     * @tc.expected: missing, empty and overflow tags all fall back to empty, interval is read.
     */
    FileUtil::RemoveFile("/data/service/el1/public/hiview/hisysevent.def");
    FileUtil::RenameFile("/data/service/el1/public/hiview/hisysevent_more.def",
        "/data/service/el1/public/hiview/hisysevent.def");
    RemoveConfigVerFile();
    EventJsonParser::GetInstance()->ReadDefFile();

    auto parser = EventJsonParser::GetInstance();
    // event without a tag keeps a null tag
    ASSERT_EQ(parser->GetTagByDomainAndName("MORE_DOMAIN", "NOTAG_NAME"), "");
    // event with an empty tag
    ASSERT_EQ(parser->GetTagByDomainAndName("MORE_DOMAIN", "EMPTYTAG_NAME"), "");
    // event with an overlong tag
    ASSERT_EQ(parser->GetTagByDomainAndName("MORE_DOMAIN", "LONGTAG_NAME"), "");
    // valid name in an existing domain but not defined
    ASSERT_FALSE(parser->GetDefinedBaseInfoByDomainName("MORE_DOMAIN", "NO_SUCH_NAME").has_value());

    // event with report interval and privacy
    auto baseInfo = parser->GetDefinedBaseInfoByDomainName("MORE_DOMAIN", "INTERVAL_NAME");
    ASSERT_TRUE(baseInfo.has_value());
    ASSERT_EQ(baseInfo->reportInterval, 30);
    ASSERT_EQ(baseInfo->keyConfig.privacy, 2);
    ASSERT_EQ(parser->GetTypeByDomainAndName("MORE_DOMAIN", "INTERVAL_NAME"), 2); // 2: STATISTIC
    ASSERT_EQ(parser->GetTagByDomainAndName("MORE_DOMAIN", "INTERVAL_NAME"), "");
    ASSERT_TRUE(parser->GetPreserveByDomainAndName("MORE_DOMAIN", "NOTAG_NAME"));
}
} // namespace HiviewDFX
} // namespace OHOS
