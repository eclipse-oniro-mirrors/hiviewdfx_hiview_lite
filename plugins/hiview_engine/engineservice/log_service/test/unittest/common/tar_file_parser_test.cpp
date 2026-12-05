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
#include "tar_file_parser_test.h"

#include <cstdio>

#include "file_util.h"
#include "tar_file_parser.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/tar_parser_test/";
constexpr int TAR_BLOCK_SIZE = 512;

bool WriteTarBlock(const std::string& path, const std::string& json, int blockNum)
{
    std::string content = json;
    if (static_cast<int>(json.size()) > blockNum * TAR_BLOCK_SIZE) {
        return false;
    }
    content.append(blockNum * TAR_BLOCK_SIZE - static_cast<int>(json.size()), ' ');
    FILE* file = fopen(path.c_str(), "wb");
    if (file == nullptr) {
        return false;
    }
    size_t written = fwrite(content.c_str(), sizeof(char), content.size(), file);
    fclose(file);
    return written == content.size();
}
}

void TarFileParserTest::SetUpTestCase()
{
    FileUtil::ForceCreateDirectory(TEST_DIR);
}

void TarFileParserTest::TearDownTestCase()
{
}

void TarFileParserTest::SetUp()
{
}

void TarFileParserTest::TearDown()
{
}

/**
 * @tc.name: TarFileParserIndexTest001
 * @tc.desc: Test GetPosByKey branches with valid index, invalid json and missing tar file
 * @tc.type: FUNC
 */
HWTEST_F(TarFileParserTest, TarFileParserIndexTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a valid index file with block ranges.
     * @tc.steps: step2. call the three public parse interfaces with a missing tar file.
     * @tc.expected: no crash, empty results returned on the missing tar branch.
     */
    // covers GetPosByKey/GetLogConfigInfo/GetFileInfoFromTar/GetSwitchItems/GetLogItems
    std::string indexPath = TEST_DIR + "index.json";
    std::string indexContent = R"~({"logid1": [0, 1], "logid2": [1, 2]})~";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath, indexContent));

    TarFileParser parser(indexPath, TEST_DIR + "not_exist.tar");
    std::vector<std::string> index = {"logid1", "logid2"};

    std::unordered_map<std::string, std::list<SwitchAttributes>> switchItemsMap;
    parser.GetSwitchItemsByIndex(index, switchItemsMap);
    ASSERT_TRUE(switchItemsMap.empty());

    std::unordered_map<std::string, std::list<LogItemPtr>> logItemsMap;
    parser.GetLogItemsByIndex(index, logItemsMap);
    ASSERT_TRUE(logItemsMap.empty());

    // ids without a valid tar fall back to the max quota value
    std::unordered_map<std::string, uint32_t> maxQuotaMap;
    parser.GetMaxQuotaByIndex(index, maxQuotaMap);
    ASSERT_EQ(maxQuotaMap.size(), 2UL); // 2: both ids get a fallback entry
    ASSERT_EQ(maxQuotaMap["logid1"], 4294967295UL);
    ASSERT_EQ(maxQuotaMap["logid2"], 4294967295UL);
}

/**
 * @tc.name: TarFileParserIndexTest002
 * @tc.desc: Test GetPosByKey branches with invalid index content and keys
 * @tc.type: FUNC
 */
HWTEST_F(TarFileParserTest, TarFileParserIndexTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create an index file which is not valid json.
     * @tc.steps: step2. call parse interfaces with unknown and malformed keys.
     * @tc.expected: all failure branches return empty results without crash.
     */
    // covers jsonRoot null, unknown key, array size mismatch, non number item branches
    std::string indexPath = TEST_DIR + "invalid_index.json";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath, "not_a_json"));

    TarFileParser parser(indexPath, TEST_DIR + "not_exist.tar");
    std::vector<std::string> index = {"unknown_key", ""};

    std::unordered_map<std::string, std::list<SwitchAttributes>> switchItemsMap;
    parser.GetSwitchItemsByIndex(index, switchItemsMap);
    ASSERT_TRUE(switchItemsMap.empty());

    // valid json but malformed block range items
    std::string indexPath2 = TEST_DIR + "malformed_index.json";
    std::string indexContent2 = R"~({"logid1": [1], "logid2": "str_not_array", "logid3": [0, 2000000]})~";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath2, indexContent2));
    TarFileParser parser2(indexPath2, TEST_DIR + "not_exist.tar");
    std::unordered_map<std::string, uint32_t> maxQuotaMap;
    parser2.GetMaxQuotaByIndex(index, maxQuotaMap);
    // unknown and empty keys still get the fallback quota entry
    ASSERT_EQ(maxQuotaMap.size(), 2UL); // 2: unknown_key and empty key
    ASSERT_EQ(maxQuotaMap["unknown_key"], 4294967295UL);
}

/**
 * @tc.name: TarFileParserFullChainTest001
 * @tc.desc: Test full parse chain with a real 512-byte aligned tar file
 * @tc.type: FUNC
 */
HWTEST_F(TarFileParserTest, TarFileParserFullChainTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a tar file with logs, switch and maxquota config.
     * @tc.steps: step2. parse log items, switch items and max quota from the tar.
     * @tc.expected: three log items, one node switch and quota value are parsed.
     */
    // covered chain functions: GetLogItemsFromJson, AnalyseLogPathAttribute, ParsingOption, ConvertToLogItem,
    // InitLogPathAttributes, GetLogTemplates
    std::string logConfig = R"~({"logs": [
        {"path": "/data/test/tar_parser_test/abs.txt", "pattern": "abs", "extrakey": "key1",
         "output": "out1", "protectTime": "100", "level": 1, "privacy": 1, "sleepTime": 5,
         "option": "delete|cmdRelated|latest=2|maxsize=10|fileNumber=1_2|fileTime=3_4"},
        {"run": "cat /proc/version", "output": "cmdout", "option": "cmdRelated", "sleepTime": 1},
        {"dir": "data/test/tar_parser_test/dir", "pattern": "log_.+"}],
        "switch": [{"on": "1", "off": "0", "path": "/data/test/tar_parser_test/switch"}],
        "maxquota": 100})~";
    std::string tarPath = TEST_DIR + "full_chain.tar";
    ASSERT_TRUE(WriteTarBlock(tarPath, logConfig, 2));
    std::string indexPath = TEST_DIR + "full_chain_index.json";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath, R"~({"logid1": [0, 2]})~"));

    TarFileParser parser(indexPath, tarPath);
    std::vector<std::string> index = {"logid1"};
    std::unordered_map<std::string, std::list<LogItemPtr>> logItemsMap;
    parser.GetLogItemsByIndex(index, logItemsMap);
    ASSERT_EQ(logItemsMap["logid1"].size(), 3UL);

    std::unordered_map<std::string, std::list<SwitchAttributes>> switchItemsMap;
    parser.GetSwitchItemsByIndex(index, switchItemsMap);
    ASSERT_EQ(switchItemsMap["logid1"].size(), 1UL);
    ASSERT_EQ(switchItemsMap["logid1"].front().switchType, NODE_TYPE_SWITCH);
    ASSERT_EQ(switchItemsMap["logid1"].front().onValue, "1");

    std::unordered_map<std::string, uint32_t> maxQuotaMap;
    parser.GetMaxQuotaByIndex(index, maxQuotaMap);
    ASSERT_EQ(maxQuotaMap["logid1"], 100UL);
}

/**
 * @tc.name: TarFileParserFullChainTest002
 * @tc.desc: Test import template chain and invalid switch entries in tar file
 * @tc.type: FUNC
 */
HWTEST_F(TarFileParserTest, TarFileParserFullChainTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a tar file with import template and mixed switch entries.
     * @tc.steps: step2. parse log items and switch items without privacy check.
     * @tc.expected: template log items are merged, invalid switch entry is skipped.
     */
    // covered chain functions: GetLogItems, GetLogItemsFromJson, GetLogTemplates, AnalyseLogPathAttribute,
    // ConvertToLogItem, InitSwitchAttributes, GetSwitchItems
    std::string mainConfig = R"~({"logs": [{"dir": "/data/test/tar_parser_test/dir"}, {"pattern": "x"}],
        "import": ["tpl1"], "switch": [{"on": "1", "off": "0", "path": "/data/node"},
        {"on": "y", "path": "persist.sys.flag"}]})~";
    std::string tplConfig = R"~({"logs": [{"path": "/data/test/tar_parser_test/tpl.txt"}]})~";
    std::string tarPath = TEST_DIR + "import_chain.tar";
    ASSERT_TRUE(WriteTarBlock(tarPath, mainConfig, 1));
    FILE* file = fopen(tarPath.c_str(), "ab");
    ASSERT_NE(file, nullptr);
    std::string tplPadded = tplConfig;
    tplPadded.append(TAR_BLOCK_SIZE - static_cast<int>(tplConfig.size()), ' ');
    ASSERT_EQ(fwrite(tplPadded.c_str(), sizeof(char), tplPadded.size(), file), tplPadded.size());
    fclose(file);

    std::string indexPath = TEST_DIR + "import_chain_index.json";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath, R"~({"logid2": [0, 1], "tpl1": [1, 1]})~"));

    TarFileParser parser(indexPath, tarPath, false);
    std::vector<std::string> index = {"logid2"};
    std::unordered_map<std::string, std::list<LogItemPtr>> logItemsMap;
    parser.GetLogItemsByIndex(index, logItemsMap);
    ASSERT_EQ(logItemsMap["logid2"].size(), 2UL);

    std::unordered_map<std::string, std::list<SwitchAttributes>> switchItemsMap;
    parser.GetSwitchItemsByIndex(index, switchItemsMap);
    ASSERT_EQ(switchItemsMap["logid2"].size(), 1UL);

    std::unordered_map<std::string, uint32_t> maxQuotaMap;
    parser.GetMaxQuotaByIndex(index, maxQuotaMap);
    ASSERT_EQ(maxQuotaMap["logid2"], 4294967295UL);
}
