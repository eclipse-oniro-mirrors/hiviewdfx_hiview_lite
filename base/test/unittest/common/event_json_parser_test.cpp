/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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
    std::string dir = "/data/system/hiview/";
    FileUtil::RenameFile(dir + srcFileName, dir + destFileName);
}

void RemoveConfigVerFile()
{
    FileUtil::RemoveFile("/data/system/hiview/unzip_configs/sys_event_def/hiview_config_version");
}

// 恢复被测试覆盖的板上系统 def 状态：本测试将小 def rename 成
// /data/system/hiview/hisysevent.def（cloud 位置）并删除 unzip 版本文件，
// 会使后续消费者（EventValidator 等测试）解析到残缺 def。每用例结束必须还原。
void RestoreDefFile()
{
    FileUtil::CopyFile("/system/etc/hiview/hisysevent.def", "/data/system/hiview/hisysevent.def");
    FileUtil::RemoveFile("/data/system/hiview/unzip_configs/sys_event_def/hisysevent.def");
    RemoveConfigVerFile();
    FileUtil::RemoveFile("/data/system/hiview/hisysevent_normal.def");
    FileUtil::RemoveFile("/data/system/hiview/hisysevent_invalid.def");
    FileUtil::RemoveFile("/data/system/hiview/hisysevent_update.def");
    FileUtil::RemoveFile("/data/system/hiview/hisysevent_with_collect.def");
    FileUtil::RemoveFile("/data/system/hiview/hiview_config_version");
}

// 测试 def 资源（test/resource/config/hisysevent_*.def）不会被部署到板上，
// 且 RestoreDefFile 会删除残留，测试必须自包含生成所需的小 def 文件。
void PrepareDefFiles()
{
    FileUtil::ForceCreateDirectory("/data/system/hiview/");
        FileUtil::SaveStringToFile("/data/system/hiview/hiview_config_version", "99999999.9999");
    FileUtil::SaveStringToFile("/data/system/hiview/hisysevent_normal.def", R"({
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
    FileUtil::SaveStringToFile("/data/system/hiview/hisysevent_invalid.def", R"({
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
    FileUtil::SaveStringToFile("/data/system/hiview/hisysevent_update.def", R"({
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
    FileUtil::SaveStringToFile("/data/system/hiview/hisysevent_with_collect.def", R"({
    "FIRST_TEST_DOMAIN": {
        "FIRST_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "desc": "test",
                "privacy": 1,
                "preserve": false,
                "collect": true
            }
        },
        "SECOND_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "desc": "test",
                "privacy": 1,
                "preserve": true,
                "collect": true,
                "reportInterval": 180
            }
        },
        "THIRD_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "desc": "test",
                "privacy": 1,
                "collect": true,
                "reportInterval": 0
            }
        },
        "FORTH_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "desc": "test",
                "privacy": 1,
                "preserve": true
            }
        }
    },
    "SECOND_TEST_DOMAIN": {
        "FIRST_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "desc": "test",
                "privacy": 1,
                "preserve": true,
                "collect": true
            }
        },
        "SECOND_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "desc": "test",
                "privacy": 1,
                "preserve": true,
                "collect": true
            }
        },
        "THIRD_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "desc": "test",
                "privacy": 1,
                "collect": true
            }
        },
        "FORTH_TEST_NAME": {
            "__BASE": {
                "type": "BEHAVIOR",
                "level": "CRITICAL",
                "desc": "test",
                "privacy": 1,
                "preserve": true
            }
        }
    }
})");
}

bool IsVectorContain(const std::vector<std::string>& list,
    const std::string& content)
{
    auto ret = std::find(list.begin(), list.end(), content);
    return ret != list.end();
}
}

void EventJsonParserTest::SetUpTestCase()
{
    PrepareDefFiles();
}

void EventJsonParserTest::TearDownTestCase() {}

void EventJsonParserTest::SetUp()
{
    // 每用例重建: TearDown 的 RestoreDefFile 会删除测试小 def,
    // 下一用例 rename 前必须重新生成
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
    ASSERT_EQ(baseInfo, nullptr);

    ExportEventList list;
    EventJsonParser::GetInstance()->GetAllCollectEvents(list, 0);
    ASSERT_EQ(list.size(), 0);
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
    ASSERT_EQ(configBaseInfo, nullptr);
}

/**
 * @tc.name: EventJsonParserTest002
 * @tc.desc: hisysevent def file been updated
 * @tc.type: FUNC
 * @tc.require: IBIY90
 */
HWTEST_F(EventJsonParserTest, EventJsonParserTest002, testing::ext::TestSize.Level0)
{
    // covered chain functions: ParseBaseConfig, ParseEventParamInfo, DoUnzipFile

    RenameDefFile("hisysevent_normal.def", "hisysevent.def");
    RemoveConfigVerFile();
    EventJsonParser::GetInstance()->ReadDefFile(); // init to read def file

    EventJsonParser::GetInstance()->OnConfigUpdate();

    auto configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME);
    ASSERT_NE(configBaseInfo, nullptr);
    ASSERT_EQ(configBaseInfo->keyConfig.privacy, PRIVACY_LEVEL_SECRET);

    ASSERT_EQ(EventJsonParser::GetInstance()->GetTagByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME),
        "FIRST_TEST_CASE");
    ASSERT_EQ(EventJsonParser::GetInstance()->GetTypeByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME),
        FIRST_TEST_EVENT_TYPE);
    ASSERT_EQ(EventJsonParser::GetInstance()->GetPreserveByDomainAndName(FIRST_TEST_DOMAIN, FIRST_TEST_NAME), false);
    configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME);
    ASSERT_NE(configBaseInfo, nullptr);
    ASSERT_FALSE(configBaseInfo->keyConfig.preserve);
    ASSERT_EQ(configBaseInfo->keyConfig.privacy, PRIVACY_LEVEL_SECRET);

    ASSERT_EQ(EventJsonParser::GetInstance()->GetTagByDomainAndName(SECOND_TEST_DOMAIN, SECOND_TEST_NAME),
        "SECOND_TEST_CASE");
    ASSERT_EQ(EventJsonParser::GetInstance()->GetTypeByDomainAndName(SECOND_TEST_DOMAIN, SECOND_TEST_NAME),
        SECOND_TEST_EVENT_TYPE);
    ASSERT_EQ(EventJsonParser::GetInstance()->GetPreserveByDomainAndName(SECOND_TEST_DOMAIN, SECOND_TEST_NAME), true);
    configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(SECOND_TEST_DOMAIN,
        SECOND_TEST_NAME);
    ASSERT_NE(configBaseInfo, nullptr);
    ASSERT_TRUE(configBaseInfo->keyConfig.preserve);
    ASSERT_EQ(configBaseInfo->keyConfig.privacy, DEFAULT_PRIVACY);

    // valid domain, invalid name
    configBaseInfo = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN, "INVALID_NAME");
    ASSERT_EQ(configBaseInfo, nullptr);

    RenameDefFile("hisysevent_update.def", "hisysevent.def");
    RemoveConfigVerFile();
    EventJsonParser::GetInstance()->OnConfigUpdate();

    auto firstEventUpdated = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName(FIRST_TEST_DOMAIN,
        FIRST_TEST_NAME);
    ASSERT_NE(firstEventUpdated, nullptr);
    ASSERT_EQ(firstEventUpdated->keyConfig.privacy, PRIVACY_LEVEL_SENSITIVE);
    auto thirdEventUpdated = EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName("THIRD_TEST_DOMAIN",
        "THIRD_TEST_NAME");
    ASSERT_NE(thirdEventUpdated, nullptr);
    ASSERT_EQ(thirdEventUpdated->keyConfig.privacy, PRIVACY_LEVEL_SECRET);
}

/**
 * @tc.name: EventJsonParserTest003
 * @tc.desc: get all export events which is configured to export from def from by calling GetAllCollectEvents
 * @tc.type: FUNC
 * @tc.require: IBIY90
 */
HWTEST_F(EventJsonParserTest, EventJsonParserTest003, testing::ext::TestSize.Level0)
{
    RenameDefFile("hisysevent_with_collect.def", "hisysevent.def");
    RemoveConfigVerFile();
    EventJsonParser::GetInstance()->ReadDefFile(); // init to read def file

    EventJsonParser::GetInstance()->OnConfigUpdate();

    ExportEventList list;
    EventJsonParser::GetInstance()->GetAllCollectEvents(list, -1); // -1 means no filter
    ASSERT_EQ(list.size(), 2); // 2 is the expected length

    auto firstDomainDef = list.find(FIRST_TEST_DOMAIN);
    ASSERT_NE(firstDomainDef, list.end());
    ASSERT_FALSE(IsVectorContain(firstDomainDef->second, FIRST_TEST_NAME));
    ASSERT_TRUE(IsVectorContain(firstDomainDef->second, SECOND_TEST_NAME));
    ASSERT_TRUE(IsVectorContain(firstDomainDef->second, THIRD_TEST_NAME));
    ASSERT_FALSE(IsVectorContain(firstDomainDef->second, FORTH_TEST_NAME));

    auto secondDomainDef = list.find(SECOND_TEST_DOMAIN);
    ASSERT_NE(secondDomainDef, list.end());
    ASSERT_TRUE(IsVectorContain(secondDomainDef->second, FIRST_TEST_NAME));
    ASSERT_TRUE(IsVectorContain(secondDomainDef->second, SECOND_TEST_NAME));
    ASSERT_TRUE(IsVectorContain(secondDomainDef->second, THIRD_TEST_NAME));
    ASSERT_FALSE(IsVectorContain(secondDomainDef->second, FORTH_TEST_NAME));

    ExportEventList list2;
    EventJsonParser::GetInstance()->GetAllCollectEvents(list2, 180); // filt event whose report interval is 180
    ASSERT_FALSE(list2.empty());

    ExportEventList list3;
    EventJsonParser::GetInstance()->GetAllCollectEvents(list3, 0); // filt event whose report interval is 0
    ASSERT_EQ(list3.size(), 2); // 2 is the expected length

    ExportEventList list4;
    EventJsonParser::GetInstance()->GetAllCollectEvents(list4, 1821); // filt event whose report interval is 1821
    ASSERT_TRUE(list4.empty());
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
    ASSERT_NE(configBaseInfo, nullptr);
    // not-defined domain returns default value
    ASSERT_EQ(EventJsonParser::GetInstance()->GetTagByDomainAndName("NOT_DEF_DOMAIN",
        "NOT_DEF_NAME"), "");
    ASSERT_EQ(EventJsonParser::GetInstance()->GetPreserveByDomainAndName("NOT_DEF_DOMAIN",
        "NOT_DEF_NAME"), true);
    ASSERT_EQ(EventJsonParser::GetInstance()->GetDefinedBaseInfoByDomainName("NOT_DEF_DOMAIN",
        "NOT_DEF_NAME"), nullptr);
}
} // namespace HiviewDFX
} // namespace OHOS
