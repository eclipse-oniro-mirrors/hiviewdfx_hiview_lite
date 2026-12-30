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
#include "i_privacy_controller.h"
#include "privacy_manager.h"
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
    (void)fclose(file);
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
    (void)fclose(file);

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

namespace OHOS {
namespace HiviewDFX {
void IPrivacyController::OnConfigUpdate() {}
bool IPrivacyController::IsUeEnabled()
{
    return true;
}
}
}

namespace {
class DenyAllController : public IPrivacyController {
public:
    bool IsAllowed(const std::string& domain, uint8_t type, const std::string& level, uint8_t privacy)
    {
        return false;
    }
    bool IsAllowed(uint8_t level, uint8_t privacy) override
    {
        return false;
    }
    bool IsPrivacyAllowed(uint8_t privacy) override
    {
        return false;
    }
};
}

/**
 * @tc.name: TarFileParserIndexErrorTest003
 * @tc.desc: Test index parse error branches with an existing tar file
 * @tc.type: FUNC
 */
HWTEST_F(TarFileParserTest, TarFileParserIndexErrorTest003, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a one block tar with non-json content.
     * @tc.steps: step2. parse with invalid json index and malformed block range entries.
     * @tc.expected: all error branches are skipped and quota falls back to max value.
     */
    // covers jsonRoot null, short array, non-array value, non-number start/block,
    // block num overflow, negative start position and short read branches
    std::string tarPath = TEST_DIR + "err_chain.tar";
    ASSERT_TRUE(WriteTarBlock(tarPath, "not_json_content", 1));

    std::string indexPath = TEST_DIR + "err_index.json";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath, "not_a_json"));
    TarFileParser parser(indexPath, tarPath);
    std::unordered_map<std::string, uint32_t> quotaMap;
    parser.GetMaxQuotaByIndex({"logid1"}, quotaMap);
    ASSERT_EQ(quotaMap["logid1"], 4294967295UL);

    std::string indexPath2 = TEST_DIR + "err_index2.json";
    std::string indexContent2 =
        R"~({"a1": [1], "a2": "str", "a3": ["x", 1], "a4": [1, "y"], "a5": [0, 101],
        "a6": [-5, 1], "a7": [0, 2]})~";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath2, indexContent2));
    TarFileParser parser2(indexPath2, tarPath);
    std::vector<std::string> index2 = {"a1", "a2", "a3", "a4", "a5", "a6", "a7"};
    std::unordered_map<std::string, uint32_t> quotaMap2;
    parser2.GetMaxQuotaByIndex(index2, quotaMap2);
    ASSERT_EQ(quotaMap2.size(), 7UL); // 7: all ids fall back to the max quota

    // the tar content is not valid json, covering parse failure of log info
    std::string indexPath3 = TEST_DIR + "err_index3.json";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath3, R"~({"a7": [0, 1]})~"));
    TarFileParser parser3(indexPath3, tarPath);
    std::unordered_map<std::string, std::list<SwitchAttributes>> switchItemsMap;
    parser3.GetSwitchItemsByIndex({"a7"}, switchItemsMap);
    ASSERT_EQ(switchItemsMap["a7"].size(), 0UL);
    std::unordered_map<std::string, std::list<LogItemPtr>> logItemsMap;
    parser3.GetLogItemsByIndex({"a7"}, logItemsMap);
    ASSERT_TRUE(logItemsMap.empty());
}

/**
 * @tc.name: TarFileParserJsonBranchTest004
 * @tc.desc: Test json content branches with privacy controller denied
 * @tc.type: FUNC
 */
HWTEST_F(TarFileParserTest, TarFileParserJsonBranchTest004, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a tar with path/dir/option/switch/import edge entries.
     * @tc.steps: step2. parse with a denied privacy controller then without it.
     * @tc.expected: denied parse returns no items, normal parse returns five items.
     */
    // covers UnifyDirPath empty/trailing-slash/placeholder branches, ParsingOption empty value,
    // latest without digit, latest overflow, fileNumber without range, unknown option,
    // switch missing-on and param-type switch, import non-string and missing template
    std::string logConfig = R"~({"logs": [
        {"path": "", "option": ""},
        {"path": "/data/test/tar_parser_test/opt.log", "option": "latest="},
        {"path": "/data/test/tar_parser_test/opt.log", "option": "latest=9999999999|fileNumber=1|unknownopt"},
        {"dir": "/data/test/tar_parser_test/trail/"},
        {"dir": "#placeholder", "pattern": "p"}],
        "switch": [{"off": "0", "path": "/data/node"},
        {"on": "1", "off": "0", "path": "persist.sys.flag"}],
        "import": [42, "tpl_missing"]})~";
    std::string tarPath = TEST_DIR + "json_branch.tar";
    ASSERT_TRUE(WriteTarBlock(tarPath, logConfig, 2));
    std::string indexPath = TEST_DIR + "json_branch_index.json";
    ASSERT_TRUE(FileUtil::SaveStringToFile(indexPath, R"~({"logid1": [0, 2]})~"));
    std::vector<std::string> index = {"logid1"};

    PrivacyManager::SetPrivacyController(std::make_shared<DenyAllController>());
    TarFileParser denyParser(indexPath, tarPath, true);
    std::unordered_map<std::string, std::list<LogItemPtr>> denyItemsMap;
    denyParser.GetLogItemsByIndex(index, denyItemsMap);
    ASSERT_EQ(denyItemsMap["logid1"].size(), 0UL);
    PrivacyManager::SetPrivacyController(nullptr);

    TarFileParser parser(indexPath, tarPath, false);
    std::unordered_map<std::string, std::list<LogItemPtr>> logItemsMap;
    parser.GetLogItemsByIndex(index, logItemsMap);
    ASSERT_EQ(logItemsMap["logid1"].size(), 5UL);

    std::unordered_map<std::string, std::list<SwitchAttributes>> switchItemsMap;
    parser.GetSwitchItemsByIndex(index, switchItemsMap);
    ASSERT_EQ(switchItemsMap["logid1"].size(), 1UL);
    ASSERT_EQ(switchItemsMap["logid1"].front().switchType, PARAM_TYPE_SWITCH);

    std::unordered_map<std::string, uint32_t> maxQuotaMap;
    parser.GetMaxQuotaByIndex(index, maxQuotaMap);
    ASSERT_EQ(maxQuotaMap["logid1"], 4294967295UL);
}

/**
 * @tc.name: TarFileParserEmptyArrayTest005
 * @tc.desc: Test empty logs/import arrays and missing logs key in tar content
 * @tc.type: FUNC
 */
HWTEST_F(TarFileParserTest, TarFileParserEmptyArrayTest005, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a tar with empty logs and import arrays.
     * @tc.steps: step2. create a tar without the logs key but with one switch.
     * @tc.expected: empty logs return no items, missing logs key returns no items.
     */
    // covers empty logs/import loop branches and the missing logs key branch
    std::string emptyCfg = R"~({"logs": [], "import": []})~";
    std::string emptyTar = TEST_DIR + "empty_array.tar";
    ASSERT_TRUE(WriteTarBlock(emptyTar, emptyCfg, 1));
    std::string emptyIndex = TEST_DIR + "empty_array_index.json";
    ASSERT_TRUE(FileUtil::SaveStringToFile(emptyIndex, R"~({"logid2": [0, 1]})~"));
    TarFileParser emptyParser(emptyIndex, emptyTar);
    std::vector<std::string> index = {"logid2"};
    std::unordered_map<std::string, std::list<LogItemPtr>> emptyItemsMap;
    emptyParser.GetLogItemsByIndex(index, emptyItemsMap);
    ASSERT_EQ(emptyItemsMap["logid2"].size(), 0UL);
    std::unordered_map<std::string, std::list<SwitchAttributes>> emptySwitchMap;
    emptyParser.GetSwitchItemsByIndex(index, emptySwitchMap);
    ASSERT_EQ(emptySwitchMap["logid2"].size(), 0UL);

    std::string noLogsCfg = R"~({ "switch" : [{ "on" : "1", "off" : "0", "path" : "/data/node" }]})~";
    std::string noLogsTar = TEST_DIR + "no_logs.tar";
    ASSERT_TRUE(WriteTarBlock(noLogsTar, noLogsCfg, 1));
    std::string noLogsIndex = TEST_DIR + "no_logs_index.json";
    ASSERT_TRUE(FileUtil::SaveStringToFile(noLogsIndex, R"~({"logid3": [0, 1]})~"));
    TarFileParser noLogsParser(noLogsIndex, noLogsTar);
    std::unordered_map<std::string, std::list<LogItemPtr>> noLogsItemsMap;
    noLogsParser.GetLogItemsByIndex({"logid3"}, noLogsItemsMap);
    ASSERT_EQ(noLogsItemsMap["logid3"].size(), 0UL);
    std::unordered_map<std::string, std::list<SwitchAttributes>> noLogsSwitchMap;
    noLogsParser.GetSwitchItemsByIndex({"logid3"}, noLogsSwitchMap);
    ASSERT_EQ(noLogsSwitchMap["logid3"].size(), 1UL);
    ASSERT_EQ(noLogsSwitchMap["logid3"].front().switchType, NODE_TYPE_SWITCH);
}
