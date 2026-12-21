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
#include "log_file_manager_test.h"

#include "file_util.h"
#include "log_file_manager.h"
#include "log_item.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/log_file_manager_test/";
}

void LogFileManagerTest::SetUpTestCase()
{
    FileUtil::ForceCreateDirectory(TEST_DIR);
}

void LogFileManagerTest::TearDownTestCase()
{
}

void LogFileManagerTest::SetUp()
{
}

void LogFileManagerTest::TearDown()
{
}

/**
 * @tc.name: LogFileManagerConfigTest001
 * @tc.desc: Test LogFileManager config path init and quota query with missing config files
 * @tc.type: FUNC
 */
HWTEST_F(LogFileManagerTest, LogFileManagerConfigTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. construct the manager without any version file.
     * @tc.steps: step2. create a cloud version file and query quota of each business type.
     * @tc.expected: local config path is used and quota falls back to max value.
     */
    // covered chain functions: InitConfigPath, GetConfigVersion, GetLogFileNameByType,
    // GetIndexFileNameByType, GetMaxQuota, GetMaintainFilePath, GetConfigDir
    LogFileManager manager(true);
    ASSERT_EQ(manager.GetConfigDir(), "/system/etc/hiview/");
    ASSERT_FALSE(manager.GetMaintainFilePath().empty());

    ASSERT_TRUE(FileUtil::SaveStringToFile("/data/service/el1/public/hiview/hiview_config_version", "3.1"));
    LogFileManager managerWithCloud(true);
    ASSERT_EQ(managerWithCloud.GetConfigDir(), "/system/etc/hiview/");
    FileUtil::RemoveFile("/data/service/el1/public/hiview/hiview_config_version");

    auto quota = manager.GetMaxQuota(LOG_BUSINESS_TYPE_BETACLUB, {"1"});
    ASSERT_EQ(quota["1"], 4294967295UL); // max uint32 value
    manager.GetMaxQuota(LOG_BUSINESS_TYPE_REMOTE_LOG, {"2"});
    manager.GetMaxQuota(LOG_BUSINESS_TYPE_FAULT, {"3"});
    manager.GetMaxQuota(LOG_BUSINESS_TYPE_PROTOCOL, {"4"});
    manager.GetMaxQuota(LOG_BUSINESS_TYPE_EDM_LOG, {"5"});
    auto unknownQuota = manager.GetMaxQuota(LOG_BUSINESS_TYPE_UNKNOWN, {"6"});
    ASSERT_TRUE(unknownQuota.empty());
}

/**
 * @tc.name: LogFileManagerItemsTest001
 * @tc.desc: Test LogFileManager switch list, log items and pack list with missing tar files
 * @tc.type: FUNC
 */
HWTEST_F(LogFileManagerTest, LogFileManagerItemsTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. query switch list with remote log ids.
     * @tc.steps: step2. query log items by domain and event name, then build pack list.
     * @tc.expected: all results are empty without tar config files.
     */
    // covered chain functions: GetSwitchList, GetLogItems, GetLogPackList, ExtractCmdItem,
    // GetLogListFromItems, SplitParams, RecordMaintainInfo
    LogFileManager manager(true);
    std::unordered_map<std::string, std::list<SwitchAttributes>> switchItemsMap;
    ASSERT_TRUE(manager.GetSwitchList({1, 2}, switchItemsMap));
    ASSERT_TRUE(switchItemsMap.empty());

    std::list<LogItemPtr> logItems;
    manager.GetLogItems(LOG_BUSINESS_TYPE_FAULT, "DEMO_DOMAIN", "DEMO_EVENT", logItems);
    ASSERT_TRUE(logItems.empty());

    std::unordered_map<std::string, std::list<LogPackUnit>> logPackList;
    std::list<LogItemPtr> cmdList;
    std::unordered_map<std::string, std::string> paramMap = {{"1", "k1:v1"}};
    manager.GetLogPackList(LOG_BUSINESS_TYPE_BETACLUB, {"1"}, paramMap, logPackList, cmdList);
    ASSERT_TRUE(cmdList.empty());
    ASSERT_TRUE(logPackList.empty());
}

/**
 * @tc.name: LogFileManagerFaultListTest001
 * @tc.desc: Test LogFileManager GetFaultLogListFromItems with mixed log items
 * @tc.type: FUNC
 */
HWTEST_F(LogFileManagerTest, LogFileManagerFaultListTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. build absolute, dropped and hilog log items with real files.
     * @tc.steps: step2. collect fault log list from the mixed items.
     * @tc.expected: only the absolute file is kept after extra key and hilog filters.
     */
    // covered chain functions: GetFaultLogListFromItems, CheckExtra, CollectLogFile, RecordMaintainInfo
    std::string absFile = TEST_DIR + "fault_a.txt";
    ASSERT_TRUE(FileUtil::SaveStringToFile(absFile, "fault log"));
    FileUtil::ForceCreateDirectory("/data/log/hilog/");
    ASSERT_TRUE(FileUtil::SaveStringToFile("/data/log/hilog/hilog.996", "hilog"));

    LogPathAttributes absAttrs;
    absAttrs.fullPath = absFile;
    auto absItem = std::make_shared<AbsoluteLogItem>(absAttrs, 0);
    LogPathAttributes dropAttrs;
    dropAttrs.fullPath = absFile;
    dropAttrs.extraKey = "KEY_[0-9]+";
    auto dropItem = std::make_shared<AbsoluteLogItem>(dropAttrs, 0);
    LogPathAttributes hilogAttrs;
    hilogAttrs.dirPath = "/data/log/hilog/";
    hilogAttrs.pattern = "hilog.996";
    hilogAttrs.latestNum = 1;
    auto hilogItem = std::make_shared<RegularMatchedLogItem>(hilogAttrs, 0);

    std::list<LogItemPtr> logItems = {absItem, dropItem, hilogItem};
    std::unordered_map<std::string, std::string> paramMap;
    std::list<LogPackUnit> logPackList;
    LogFileManager manager(true);
    manager.GetFaultLogListFromItems(logItems, paramMap, logPackList);
    ASSERT_EQ(logPackList.size(), 1UL);
    ASSERT_EQ(logPackList.front().logSrcPath_, absFile);
    FileUtil::RemoveFile("/data/log/hilog/hilog.996");
}

/**
 * @tc.name: LogFileManagerDeleteFilterTest001
 * @tc.desc: Test LogFileManager DeleteFiles and FilterLogFileList with dest path collision
 * @tc.type: FUNC
 */
HWTEST_F(LogFileManagerTest, LogFileManagerDeleteFilterTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. delete files with the delete flag, keep others.
     * @tc.steps: step2. filter a pack list with a manual dest path and a collision.
     * @tc.expected: flagged files are removed, collided dest path is renamed.
     */
    // covered chain functions: DeleteFiles, FilterLogFileList, RenameDestFile, GetDestFilePath
    LogFileManager manager(true);
    std::string delFile = TEST_DIR + "to_delete.log";
    std::string keepFile = TEST_DIR + "to_keep.log";
    ASSERT_TRUE(FileUtil::SaveStringToFile(delFile, "x"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(keepFile, "x"));
    std::list<LogPackUnit> delList = {LogPackUnit(delFile, true),
        LogPackUnit(TEST_DIR + "not_exist.log", true), LogPackUnit(keepFile, false)};
    manager.DeleteFiles(delList);
    ASSERT_FALSE(FileUtil::FileExists(delFile));
    ASSERT_TRUE(FileUtil::FileExists(keepFile));

    std::list<LogPackUnit> filterList = {LogPackUnit(TEST_DIR + "shared/z.log", false, "manual/dest.log"),
        LogPackUnit("/data/test/log_file_manager_test/shared/z.log", false),
        LogPackUnit("/data/test/other/shared/z.log", false)};
    manager.FilterLogFileList(filterList);
    ASSERT_EQ(filterList.front().logDestPath_, "manual/dest.log");
    auto filterIter = filterList.begin();
    ++filterIter;
    ASSERT_EQ(filterIter->logDestPath_, "shared/z.log"); // first computed dest
    ++filterIter;
    ASSERT_TRUE(filterIter->logDestPath_.find("data_test_other_shared_z.log") != std::string::npos);

    std::unordered_map<std::string, std::list<LogPackUnit>> packMap = {{"id", filterList}};
    manager.FilterLogFileList(packMap);
    ASSERT_EQ(packMap["id"].size(), 3UL); // 3: filter keeps all entries
}

/**
 * @tc.name: LogFileManagerApiTest002
 * @tc.desc: Test manager public interfaces with empty/invalid inputs
 * @tc.type: FUNC
 */
HWTEST_F(LogFileManagerTest, LogFileManagerApiTest002, testing::ext::TestSize.Level3)
{
    LogFileManager manager(false);
    ASSERT_EQ(manager.GetConfigDir(), "/system/etc/hiview/");
    ASSERT_FALSE(manager.GetMaintainFilePath().empty());
    // empty id list quota and switch
    auto quota = manager.GetMaxQuota(LOG_BUSINESS_TYPE_BETACLUB, {});
    ASSERT_TRUE(quota.empty());
    std::unordered_map<std::string, std::list<SwitchAttributes>> switchItemsMap;
    ASSERT_TRUE(manager.GetSwitchList({}, switchItemsMap));
    // items from unknown domain
    std::list<LogItemPtr> logItems;
    manager.GetLogItems(LOG_BUSINESS_TYPE_UNKNOWN, "NOT_EXIST_DOMAIN", "NOT_EXIST_EVENT", logItems);
    ASSERT_TRUE(logItems.empty());
    // delete / filter empty lists (declare first to avoid overload ambiguity)
    std::list<LogPackUnit> emptyPackList;
    manager.DeleteFiles(emptyPackList);
    manager.FilterLogFileList(emptyPackList);
    std::unordered_map<std::string, std::list<LogPackUnit>> emptyPackMap;
    manager.FilterLogFileList(emptyPackMap);
    // maintain record and clean
    manager.RecordMaintainInfo("api-test-desc", {"content1", "content2"});
    SUCCEED();
}
