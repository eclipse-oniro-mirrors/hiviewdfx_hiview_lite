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

#include <cstdio>

#include "file_util.h"
#include "log_file_manager.h"
#include "log_item.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/log_file_manager_test/";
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

/**
 * @tc.name: LogFileManagerConfigVersionTest003
 * @tc.desc: Test config version comparison between local and cloud version files
 * @tc.type: FUNC
 */
HWTEST_F(LogFileManagerTest, LogFileManagerConfigVersionTest003, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. write local and cloud version files with different versions.
     * @tc.steps: step2. construct the manager for each version combination.
     * @tc.expected: cloud dir is used only when cloud version is strictly newer.
     */
    // covers all comparison arms of InitConfigPath: newer main, newer sub,
    // equal version, zero cloud main and missing local version file
    const std::string localFile = "/system/etc/hiview/hiview_config_version";
    const std::string cloudFile = "/data/service/el1/public/hiview/hiview_config_version";
    const std::string cloudDir = "/data/service/el1/public/hiview/";
    FileUtil::ForceCreateDirectory(cloudDir);
    ASSERT_TRUE(FileUtil::SaveStringToFile(localFile, "1.0"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(cloudFile, "2.0"));
    LogFileManager newerMain(true);
    ASSERT_EQ(newerMain.GetConfigDir(), cloudDir);
    ASSERT_TRUE(FileUtil::SaveStringToFile(cloudFile, "1.1"));
    LogFileManager newerSub(true);
    ASSERT_EQ(newerSub.GetConfigDir(), cloudDir);
    ASSERT_TRUE(FileUtil::SaveStringToFile(cloudFile, "1.0"));
    LogFileManager sameVer(true);
    ASSERT_EQ(sameVer.GetConfigDir(), "/system/etc/hiview/");
    ASSERT_TRUE(FileUtil::SaveStringToFile(cloudFile, "0.9"));
    LogFileManager olderVer(true);
    ASSERT_EQ(olderVer.GetConfigDir(), "/system/etc/hiview/");
    ASSERT_TRUE(FileUtil::RemoveFile(localFile));
    ASSERT_TRUE(FileUtil::SaveStringToFile(cloudFile, "2.0"));
    LogFileManager noLocal(true);
    ASSERT_EQ(noLocal.GetConfigDir(), "/system/etc/hiview/");
    FileUtil::RemoveFile(cloudFile);
}

/**
 * @tc.name: LogFileManagerDeepChainTest004
 * @tc.desc: Test full log pack chain with fault and betaclub configs in cloud config dir
 * @tc.type: FUNC
 */
HWTEST_F(LogFileManagerTest, LogFileManagerDeepChainTest004, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. write fault and betaclub index/tar files into the cloud config dir.
     * @tc.steps: step2. query log items by domain and build pack lists of both types.
     * @tc.expected: items are parsed, cmd item is extracted and duplicate is dropped.
     */
    // covers domain/event query, ExtractCmdItem hash/extra/cmd branches and
    // GetLogListFromItems collect/drop branches with a non empty items map
    const std::string localFile = "/system/etc/hiview/hiview_config_version";
    const std::string cloudDir = "/data/service/el1/public/hiview/";
    ASSERT_TRUE(FileUtil::SaveStringToFile(localFile, "1.0"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(cloudDir + "hiview_config_version", "2.0"));
    std::string faultCfg = R"~({"logs": [{"path": "/data/test/log_file_manager_test/fault_chain.log"}]})~";
    ASSERT_TRUE(WriteTarBlock(cloudDir + "fault.tar", faultCfg, 1));
    ASSERT_TRUE(FileUtil::SaveStringToFile(cloudDir + "fault.json",
        R"~({"COVDOM/COVEVT": [0, 1], "covf": [0, 1]})~"));
    std::string betaCfg = R"~({"logs": [
        {"run": "cat /proc/version", "output": "covcmd"},
        {"path": "/data/test/log_file_manager_test/dup.log"},
        {"path": "/data/test/log_file_manager_test/dup.log"},
        {"path": "/data/test/log_file_manager_test/dup.log", "extrakey": "KEY_[0-9]+"},
        {"path": "/data/test/log_file_manager_test/missing.log"}]})~";
    ASSERT_TRUE(WriteTarBlock(cloudDir + "betaclub.tar", betaCfg, 1));
    ASSERT_TRUE(FileUtil::SaveStringToFile(cloudDir + "betaclub.json", R"~({"covb": [0, 1]})~"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(TEST_DIR + "dup.log", "x"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(TEST_DIR + "fault_chain.log", "y"));

    LogFileManager manager(true);
    std::list<LogItemPtr> logItems;
    manager.GetLogItems(LOG_BUSINESS_TYPE_FAULT, "COVDOM", "COVEVT", logItems);
    ASSERT_EQ(logItems.size(), 1UL);

    std::unordered_map<std::string, std::list<LogPackUnit>> logPackList;
    std::list<LogItemPtr> cmdList;
    std::unordered_map<std::string, std::string> paramMap = {{"covb", ""}, {"covf", ""}};
    manager.GetLogPackList(LOG_BUSINESS_TYPE_BETACLUB, {"covb"}, paramMap, logPackList, cmdList);
    ASSERT_EQ(cmdList.size(), 1UL);
    ASSERT_EQ(logPackList["covb"].size(), 1UL);
    ASSERT_EQ(logPackList["covb"].front().logSrcPath_, TEST_DIR + "dup.log");

    std::unordered_map<std::string, std::list<LogPackUnit>> faultPackList;
    std::list<LogItemPtr> faultCmdList;
    manager.GetLogPackList(LOG_BUSINESS_TYPE_FAULT, {"covf"}, paramMap, faultPackList, faultCmdList);
    ASSERT_EQ(faultPackList["covf"].size(), 1UL);

    FileUtil::RemoveFile(cloudDir + "fault.tar");
    FileUtil::RemoveFile(cloudDir + "fault.json");
    FileUtil::RemoveFile(cloudDir + "betaclub.tar");
    FileUtil::RemoveFile(cloudDir + "betaclub.json");
    FileUtil::RemoveFile(cloudDir + "hiview_config_version");
    FileUtil::RemoveFile(localFile);
}

/**
 * @tc.name: LogFileManagerKmsgAndCleanTest005
 * @tc.desc: Test hilog_kmsg filter, non-empty directory delete failure and destructor clean
 * @tc.type: FUNC
 */
HWTEST_F(LogFileManagerTest, LogFileManagerKmsgAndCleanTest005, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. collect a hilog_kmsg file item through the fault list interface.
     * @tc.steps: step2. delete a non-empty directory and destruct with a directory maintain path.
     * @tc.expected: kmsg file is filtered out and the directory is kept after delete.
     */
    // covers the hilog_kmsg filter arm, the remove failure arm of DeleteFiles
    // and the remove failure arm of the destructor
    FileUtil::ForceCreateDirectory("/data/log/hilog/");
    ASSERT_TRUE(FileUtil::SaveStringToFile("/data/log/hilog/hilog_kmsg.7", "kmsg"));
    LogPathAttributes kmsgAttrs;
    kmsgAttrs.dirPath = "/data/log/hilog/";
    kmsgAttrs.pattern = "hilog_kmsg.*";
    kmsgAttrs.latestNum = 1;
    auto kmsgItem = std::make_shared<RegularMatchedLogItem>(kmsgAttrs, 0);
    std::list<LogItemPtr> logItems = {kmsgItem};
    std::unordered_map<std::string, std::string> paramMap;
    std::list<LogPackUnit> logPackList;
    LogFileManager manager(true);
    manager.GetFaultLogListFromItems(logItems, paramMap, logPackList);
    ASSERT_TRUE(logPackList.empty());
    FileUtil::RemoveFile("/data/log/hilog/hilog_kmsg.7");

    std::string nestedDir = TEST_DIR + "nested_dir";
    FileUtil::ForceCreateDirectory(nestedDir);
    ASSERT_TRUE(FileUtil::SaveStringToFile(nestedDir + "/inner.log", "x"));
    std::list<LogPackUnit> delList = {LogPackUnit(nestedDir, true)};
    manager.DeleteFiles(delList);
    ASSERT_TRUE(FileUtil::IsDirectory(nestedDir));
    FileUtil::RemoveFile(nestedDir + "/inner.log");
    FileUtil::ForceRemoveDirectory(nestedDir);

    {
        LogFileManager silentManager(true);
        std::string maintainPath = silentManager.GetMaintainFilePath();
        FileUtil::ForceCreateDirectory(maintainPath);
        ASSERT_TRUE(FileUtil::SaveStringToFile(maintainPath + "/keep.log", "x"));
    }
    SUCCEED();
}
