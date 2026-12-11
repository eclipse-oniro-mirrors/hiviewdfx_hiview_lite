/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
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
#include "domain_json_parser_test.h"

#include "domain_json_parser.h"
#include "file_util.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
constexpr char FIRST_TEST_DOMAIN[] = "FIRST_TEST_DOMAIN";
constexpr char FIRST_TEST_NAME[] = "FIRST_TEST_NAME";
constexpr char SECOND_TEST_DOMAIN[] = "SECOND_TEST_DOMAIN";
constexpr char SECOND_TEST_NAME[] = "SECOND_TEST_NAME";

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
}
}

void DomainJsonParserTest::SetUpTestCase()
{
    PrepareDefFiles();
}

void DomainJsonParserTest::TearDownTestCase() {}

void DomainJsonParserTest::SetUp()
{
    // 每用例重建: TearDown 的 RestoreDefFile 会删除测试小 def
    PrepareDefFiles();
}

void DomainJsonParserTest::TearDown()
{
    RestoreDefFile();
}

/**
 * @tc.name: DomainJsonParserTest001
 * @tc.desc: parse the domain location info
 * @tc.type: FUNC
 * @tc.require: IBIY90
 */
HWTEST_F(DomainJsonParserTest, DomainJsonParserTest001, testing::ext::TestSize.Level0)
{
    RenameDefFile("hisysevent_normal.def", "hisysevent.def");
    RemoveConfigVerFile();
    std::unique_ptr<DomainJsonParser> domainJsonParser(new DomainJsonParser());
    std::string defPath = "/data/system/hiview/hisysevent.def";
    domainJsonParser->CacheDomainJsonLocation(defPath);
    ASSERT_EQ(domainJsonParser->GetDomainLocationMap()->size(), 2);

    auto locationMap = domainJsonParser->GetDomainLocationMap();
    for (auto iter = locationMap->cbegin(); iter!=locationMap->cend(); iter++) {
        printf("key: %s, start: %td, length: %zu \n", iter->first.c_str(), iter->second.startPos, iter->second.length);
    }

    Json::Value firstDomainJson;
    ASSERT_EQ(domainJsonParser->ParseDomainJsonFromFile(FIRST_TEST_DOMAIN, firstDomainJson), true);
    ASSERT_EQ(firstDomainJson.getMemberNames()[0], FIRST_TEST_NAME);

    Json::Value secondDomainJson;
    ASSERT_EQ(domainJsonParser->ParseDomainJsonFromFile(SECOND_TEST_DOMAIN, secondDomainJson), true);
    ASSERT_EQ(secondDomainJson.getMemberNames()[0], SECOND_TEST_NAME);

    Json::Value domainJson;
    ASSERT_EQ(domainJsonParser->ParseDomainJsonFromFile("INVALID_TEST_DOMAIN", domainJson), false);
}
} // namespace HiviewDFX
} // namespace OHOS
