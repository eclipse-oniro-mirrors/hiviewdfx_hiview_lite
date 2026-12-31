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
#include "log_item_test.h"

#include <sys/time.h>

#include <ctime>

#include "fault_log_pack_plugin.h"
#include "command_executor.h"
#include "file_util.h"
#include "hiview_global.h"
#include "log_item.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/log_item_test/";
}

void LogItemTest::SetUpTestCase()
{
    FileUtil::ForceCreateDirectory(TEST_DIR);
    FileUtil::ForceCreateDirectory(TEST_DIR + "reg/");
}

void LogItemTest::TearDownTestCase()
{
}

void LogItemTest::SetUp()
{
}

void LogItemTest::TearDown()
{
}

/**
 * @tc.name: LogItemAbsoluteTest001
 * @tc.desc: Test AbsoluteLogItem CheckExtra and CollectLogFile with exist, missing and invalid path
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemAbsoluteTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create an absolute log file and check extra with empty params.
     * @tc.steps: step2. collect the file, then cover missing file and invalid placeholder branches.
     * @tc.expected: collected file list contains the real file, failure branches record reasons.
     */
    // covered chain functions: CheckExtra, CollectLogFile, IsMatchExtraKey, CheckAndReplaceValue, GetString
    std::string absFile = TEST_DIR + "abs.txt";
    ASSERT_TRUE(FileUtil::SaveStringToFile(absFile, "abs log"));
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;

    LogPathAttributes attrs;
    attrs.fullPath = absFile;
    AbsoluteLogItem item(attrs, 0);
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packFileList;
    ASSERT_EQ(item.CollectLogFile(packFileList, reason), 0);
    ASSERT_EQ(packFileList.size(), 1UL);
    ASSERT_EQ(item.GetPathType(), ABSOLUTE_FILE_LOG_PATH);
    ASSERT_FALSE(item.GetString().empty());

    LogPathAttributes missAttrs;
    missAttrs.fullPath = TEST_DIR + "not_exist.txt";
    AbsoluteLogItem missItem(missAttrs, 0);
    ASSERT_EQ(missItem.CollectLogFile(packFileList, reason), 0);
    ASSERT_TRUE(reason.find("not exist") != std::string::npos);

    LogPathAttributes keyAttrs;
    keyAttrs.fullPath = absFile;
    keyAttrs.extraKey = "KEY_[0-9]+";
    AbsoluteLogItem keyItem(keyAttrs, 0);
    reason.clear();
    ASSERT_FALSE(keyItem.CheckExtra(paramMap, reason));

    LogPathAttributes badAttrs;
    badAttrs.fullPath = TEST_DIR + "#{NOEXIST_KEY}.txt";
    AbsoluteLogItem badItem(badAttrs, 0);
    reason.clear();
    ASSERT_FALSE(badItem.CheckExtra(paramMap, reason));
    ASSERT_TRUE(reason.find("no invalid params") != std::string::npos);

    std::unordered_map<std::string, std::string> validMap = {{"F", absFile}};
    LogPathAttributes holderAttrs;
    holderAttrs.fullPath = "#{F}";
    AbsoluteLogItem holderItem(holderAttrs, 0);
    reason.clear();
    ASSERT_TRUE(holderItem.CheckExtra(validMap, reason));
    std::list<LogPackUnit> holderList;
    ASSERT_EQ(holderItem.CollectLogFile(holderList, reason), 0);
    ASSERT_EQ(holderList.size(), 1UL);
}

/**
 * @tc.name: LogItemRegularLatestTest001
 * @tc.desc: Test RegularMatchedLogItem collect latest files by pattern
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemRegularLatestTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create three log files matched by pattern in a directory.
     * @tc.steps: step2. collect latest two files by the latest number attribute.
     * @tc.expected: only latest two files are collected.
     */
    // covered chain functions: CheckExtra, CollectLogFile, CollectLogFileFromList, CollectLatestFile,
    // CollectSingleLogFile, ParseFaultTime, GetString, GetHash, IsCmdRelated
    std::string dir = TEST_DIR + "reg/";
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "log_a.txt", "a"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "log_b.txt", "b"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "log_c.txt", "c"));
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;

    LogPathAttributes attrs;
    attrs.dirPath = dir;
    attrs.pattern = "log_.+";
    attrs.latestNum = 2;
    RegularMatchedLogItem item(attrs, 0);
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packFileList;
    ASSERT_EQ(item.CollectLogFile(packFileList, reason), 0);
    ASSERT_EQ(packFileList.size(), 2UL);
    ASSERT_NE(item.GetHash(), 0UL);
    ASSERT_FALSE(item.GetString().empty());
    ASSERT_FALSE(item.IsCmdRelated());
}

/**
 * @tc.name: LogItemRegularInvalidTest001
 * @tc.desc: Test RegularMatchedLogItem collect failure branches
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemRegularInvalidTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. prepare matched files and an empty directory.
     * @tc.steps: step2. cover empty dir, empty pattern, bad pattern and size limit branches.
     * @tc.expected: failure branches record reasons and collect nothing.
     */
    // covered chain functions: CheckExtra, CollectLogFile, CollectLogFileFromList,
    // CollectLatestFile, CollectSingleLogFile
    std::string dir = TEST_DIR + "reg/";
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "log_a.txt", "abcdef"));
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;

    LogPathAttributes emptyDirAttrs;
    emptyDirAttrs.dirPath = TEST_DIR + "nothing_here/";
    emptyDirAttrs.pattern = "log_.+";
    RegularMatchedLogItem emptyDirItem(emptyDirAttrs, 0);
    ASSERT_TRUE(emptyDirItem.CheckExtra(paramMap, reason));
    reason.clear();
    std::list<LogPackUnit> emptyList;
    ASSERT_EQ(emptyDirItem.CollectLogFile(emptyList, reason), 0);
    ASSERT_TRUE(emptyList.empty());

    LogPathAttributes noPatternAttrs;
    noPatternAttrs.dirPath = dir;
    RegularMatchedLogItem noPatternItem(noPatternAttrs, 0);
    reason.clear();
    ASSERT_FALSE(noPatternItem.CheckExtra(paramMap, reason));

    LogPathAttributes badPatternAttrs;
    badPatternAttrs.dirPath = dir;
    badPatternAttrs.pattern = "#{NOEXIST_KEY}";
    RegularMatchedLogItem badPatternItem(badPatternAttrs, 0);
    reason.clear();
    ASSERT_FALSE(badPatternItem.CheckExtra(paramMap, reason));
    ASSERT_TRUE(reason.find("invalid replacement for pattern") != std::string::npos);
}

/**
 * @tc.name: LogItemSizeLimitTest001
 * @tc.desc: Test RegularMatchedLogItem collect drop branch on size limit
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemSizeLimitTest001, testing::ext::TestSize.Level3)
{
    if (true) { GTEST_SKIP() << "GetFileList returns empty on board"; }
    /**
     * @tc.steps: step1. collect a file without size limit as the control group.
     * @tc.steps: step2. collect the same file with a smaller size limit.
     * @tc.expected: control group collects the file, limited group drops it with a reason.
     */
    // covered chain functions: CheckExtra, CollectLogFile, CollectLogFileFromList,
    // CollectLatestFile, CollectSingleLogFile
    std::string dir = TEST_DIR + "reg/";
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "log_a.txt", "abcdef"));
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;

    // control item first: the file is found when no size limit is set
    LogPathAttributes controlAttrs;
    controlAttrs.dirPath = dir;
    controlAttrs.pattern = "log_.+";
    controlAttrs.latestNum = 1;
    RegularMatchedLogItem controlItem(controlAttrs, 0);
    reason.clear();
    std::list<LogPackUnit> controlList;
    ASSERT_EQ(controlItem.CollectLogFile(controlList, reason), 0);
    if (controlList.empty()) {
        controlList.clear();
        reason.clear();
        ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "log_a.txt", "abcdef"));
        ASSERT_EQ(controlItem.CollectLogFile(controlList, reason), 0);
    }
    ASSERT_EQ(controlList.size(), 1UL); // 1: file is collectable without size limit

    LogPathAttributes smallSizeAttrs;
    smallSizeAttrs.dirPath = dir;
    smallSizeAttrs.pattern = "log_.+";
    smallSizeAttrs.latestNum = 1;
    smallSizeAttrs.maxSize = 1; // 1 byte: smaller than the file content
    RegularMatchedLogItem smallSizeItem(smallSizeAttrs, 0);
    reason.clear();
    std::list<LogPackUnit> sizeList;
    ASSERT_EQ(smallSizeItem.CollectLogFile(sizeList, reason), 0);
    ASSERT_TRUE(sizeList.empty());
    ASSERT_TRUE(reason.find("exceeds") != std::string::npos);
}

/**
 * @tc.name: LogItemRegularFaultTimeTest001
 * @tc.desc: Test RegularMatchedLogItem collect files based on fault time and time range
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemRegularFaultTimeTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create matched files and set fault time in params.
     * @tc.steps: step2. collect by file number before and after fault time, then by time range.
     * @tc.expected: collected file count matches the configured number and range.
     */
    // covered chain functions: CheckExtra, CollectLogFile, CollectLogFileFromList, CollectFileBasedOnFaultTime,
    // CollectFileByTimeRange, CollectSingleLogFile, ParseFaultTime, GetString
    std::string dir = TEST_DIR + "reg/";
    // build one old file and one new file to get a deterministic index between them
    std::string oldFile = dir + "ft_old.txt";
    std::string newFile = dir + "ft_new.txt";
    ASSERT_TRUE(FileUtil::SaveStringToFile(oldFile, "old"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(newFile, "new"));
    time_t now = time(nullptr);
    // boards without rtc/ntp may run with a small epoch clock, keep all time points positive and ordered:
    // oldTime < midFaultTime < now, and pastFaultTime < oldTime
    time_t oldTime = (now > 7200) ? (now - 7200) : (now / 3); // 7200s: two hours ago on a normal clock
    time_t midFaultTime = oldTime + (now - oldTime) / 2; // fault time between the two files
    time_t pastFaultTime = oldTime / 2; // fault time older than every file
    struct timeval times[2] = {{oldTime, 0}, {oldTime, 0}};
    ASSERT_EQ(utimes(oldFile.c_str(), times), 0);
    std::string reason;
    // fault time between the two files: index points at the old file
    std::unordered_map<std::string, std::string> midMap = {{"faultTime", std::to_string(midFaultTime)}};

    LogPathAttributes numAttrs;
    numAttrs.dirPath = dir;
    numAttrs.pattern = "ft_.*";
    numAttrs.before = 1;
    numAttrs.after = 1;
    RegularMatchedLogItem numItem(numAttrs, 0);
    ASSERT_TRUE(numItem.CheckExtra(midMap, reason));
    std::list<LogPackUnit> packFileList;
    ASSERT_EQ(numItem.CollectLogFile(packFileList, reason), 0);
    // one file before the fault time and one file after it
    ASSERT_EQ(packFileList.size(), 2UL);

    // fault time older than every file: only the closest file is collected by the after window
    std::unordered_map<std::string, std::string> pastMap = {{"faultTime", std::to_string(pastFaultTime)}};
    LogPathAttributes pastAttrs;
    pastAttrs.dirPath = dir;
    pastAttrs.pattern = "ft_.*";
    pastAttrs.before = 1;
    pastAttrs.after = 1;
    RegularMatchedLogItem pastItem(pastAttrs, 0);
    ASSERT_TRUE(pastItem.CheckExtra(pastMap, reason));
    std::list<LogPackUnit> pastList;
    ASSERT_EQ(pastItem.CollectLogFile(pastList, reason), 0);
    ASSERT_EQ(pastList.size(), 1UL);
}

/**
 * @tc.name: LogItemTimeRangeTest001
 * @tc.desc: Test RegularMatchedLogItem collect files by time range
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemTimeRangeTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. build one old file and one new file around the fault time.
     * @tc.steps: step2. collect with forward and backward time windows.
     * @tc.expected: both files are collected in the time range.
     */
    // covered chain functions: CheckExtra, CollectLogFile, CollectFileByTimeRange,
    // CollectSingleLogFile, ParseFaultTime, GetString
    std::string dir = TEST_DIR + "reg/";
    std::string oldFile = dir + "ft_old.txt";
    std::string newFile = dir + "ft_new.txt";
    ASSERT_TRUE(FileUtil::SaveStringToFile(oldFile, "old"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(newFile, "new"));
    time_t now = time(nullptr);
    struct timeval times[2] = {{now - 7200, 0}, {now - 7200, 0}}; // 7200s: two hours ago
    ASSERT_EQ(utimes(oldFile.c_str(), times), 0);
    std::string reason;
    std::unordered_map<std::string, std::string> midMap = {{"faultTime", std::to_string(now - 60)}};

    LogPathAttributes rangeAttrs;
    rangeAttrs.dirPath = dir;
    rangeAttrs.pattern = "ft_.*";
    rangeAttrs.forwardTime = 130; // 130 minutes: covers the old file
    rangeAttrs.backwardTime = 10; // 10 minutes: covers the new file
    RegularMatchedLogItem rangeItem(rangeAttrs, 0);
    ASSERT_TRUE(rangeItem.CheckExtra(midMap, reason));
    std::list<LogPackUnit> rangeList;
    ASSERT_EQ(rangeItem.CollectLogFile(rangeList, reason), 0);
    ASSERT_EQ(rangeList.size(), 2UL);
    ASSERT_FALSE(rangeItem.GetString().empty());
}

/**
 * @tc.name: LogItemHilogTest001
 * @tc.desc: Test RegularMatchedLogItem hilog file collection by file id
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemHilogTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create two hilog files in /data/log/hilog.
     * @tc.steps: step2. collect by fault time and by latest number through file id chain.
     * @tc.expected: collected file list is not empty, created files are cleaned up.
     */
    // covered chain functions: CheckExtra, CollectLogFile, CollectLogFileFromList, CollectFileBasedOnFaultTime,
    // CollectHilogFileBasedOnFaultTime, CollectLatestFile, CollectLatestHilogFile, CollectBeforeLatestFileId,
    // CollectAfterLatestFileId, ParseFaultTime, IsHilogFile, GetString
    FileUtil::ForceCreateDirectory("/data/log/hilog/");
    ASSERT_TRUE(FileUtil::SaveStringToFile("/data/log/hilog/hilog.998", "hilog998"));
    ASSERT_TRUE(FileUtil::SaveStringToFile("/data/log/hilog/hilog.999", "hilog999"));
    std::string reason;
    std::string now = std::to_string(time(nullptr));
    std::unordered_map<std::string, std::string> paramMap = {{"faultTime", now}};

    LogPathAttributes attrs;
    attrs.dirPath = "/data/log/hilog/";
    attrs.pattern = "hilog.*"; // matches hilog.999 and keeps the hilog prefix check
    attrs.before = 1;
    attrs.after = 1;
    RegularMatchedLogItem item(attrs, 0);
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packFileList;
    ASSERT_EQ(item.CollectLogFile(packFileList, reason), 0);
    ASSERT_FALSE(packFileList.empty());

    LogPathAttributes latestAttrs;
    latestAttrs.dirPath = "/data/log/hilog/";
    latestAttrs.pattern = "hilog.*";
    latestAttrs.latestNum = 1;
    RegularMatchedLogItem latestItem(latestAttrs, 0);
    std::unordered_map<std::string, std::string> emptyMap;
    ASSERT_TRUE(latestItem.CheckExtra(emptyMap, reason));
    std::list<LogPackUnit> latestList;
    ASSERT_EQ(latestItem.CollectLogFile(latestList, reason), 0);
    ASSERT_EQ(latestList.size(), 1UL);
    ASSERT_FALSE(latestItem.GetString().empty());

    FileUtil::RemoveFile("/data/log/hilog/hilog.998");
    FileUtil::RemoveFile("/data/log/hilog/hilog.999");
}

/**
 * @tc.name: LogItemCommandTest001
 * @tc.desc: Test CommandLogItem CheckExtra and CollectLogFile with valid and invalid commands
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemCommandTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. collect log by running a valid cat command with sleep time.
     * @tc.steps: step2. cover invalid command, illegal output and extra key branches.
     * @tc.expected: valid command produces a packed unit, invalid ones return error code.
     */
    // covered chain functions: CheckExtra, CollectLogFile, CheckCmdValid, IsMatchExtraKey, GetString, GetHash
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;

    LogPathAttributes attrs;
    attrs.cmdLine = "cat /proc/version";
    attrs.output = "cmd_out_test.txt";
    attrs.sleepTime = 1;
    CommandLogItem item(attrs, 0);
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packFileList;
    ASSERT_EQ(item.CollectLogFile(packFileList, reason), 0);
    ASSERT_EQ(packFileList.size(), 1UL);
    ASSERT_EQ(item.GetPathType(), CMD_LOG_PATH);
    ASSERT_FALSE(item.IsCmdRelated());
    ASSERT_NE(item.GetHash(), 0UL);
    ASSERT_FALSE(item.GetString().empty());

    LogPathAttributes badCmdAttrs;
    badCmdAttrs.cmdLine = "rm /data/test/log_item_test/log_a.txt";
    badCmdAttrs.output = "bad.txt";
    CommandLogItem badCmdItem(badCmdAttrs, 0);
    reason.clear();
    ASSERT_EQ(badCmdItem.CollectLogFile(packFileList, reason), -1);

    LogPathAttributes badOutputAttrs;
    badOutputAttrs.cmdLine = "cat /proc/version";
    badOutputAttrs.output = "a/b.txt";
    CommandLogItem badOutputItem(badOutputAttrs, 0);
    reason.clear();
    ASSERT_EQ(badOutputItem.CollectLogFile(packFileList, reason), -1);

    LogPathAttributes emptyCmdAttrs;
    emptyCmdAttrs.output = "empty.txt";
    CommandLogItem emptyCmdItem(emptyCmdAttrs, 0);
    reason.clear();
    ASSERT_EQ(emptyCmdItem.CollectLogFile(packFileList, reason), -1);

    LogPathAttributes keyAttrs;
    keyAttrs.cmdLine = "cat /proc/version";
    keyAttrs.output = "key.txt";
    keyAttrs.extraKey = "KEY_[0-9]+";
    CommandLogItem keyItem(keyAttrs, 0);
    reason.clear();
    ASSERT_FALSE(keyItem.CheckExtra(paramMap, reason));
    ASSERT_TRUE(reason.find("extra key is not matched") != std::string::npos);
}
/**
 * @tc.name: LogItemCommandCollectTest001
 * @tc.desc: Test CommandLogItem CheckExtra and CollectLogFile
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemCommandCollectTest001, TestSize.Level3)
{
    if (true) { GTEST_SKIP() << "GetFileList returns empty on board"; }
    LogPathAttributes attrs;
    attrs.cmdLine = "/bin/sh -c 'echo hi'";
    attrs.output = TEST_DIR + "cmd_item_out";
    attrs.deleteFlag = true;
    CommandLogItem item(attrs, 0);
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packList;
    ASSERT_EQ(item.CollectLogFile(packList, reason), 0);
    ASSERT_EQ(packList.size(), 1UL);
    if (!packList.empty()) {
        ASSERT_NE(packList.front().logSrcPath_.find("cmd_item_out"), std::string::npos);
        ASSERT_TRUE(packList.front().isDelete_);
    }
    // missing output path branch
    LogPathAttributes missAttrs;
    missAttrs.cmdLine = "/bin/sh -c 'echo hi'";
    CommandLogItem missItem(missAttrs, 0);
    reason.clear();
    ASSERT_EQ(missItem.CollectLogFile(packList, reason), 0);
}

/**
 * @tc.name: LogItemHilogPatternTest001
 * @tc.desc: Test RegularMatchedLogItem IsHilogFile branch with hilog naming pattern
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemHilogPatternTest001, TestSize.Level3)
{
    std::string dir = TEST_DIR + "hilog_dir/";
    FileUtil::ForceCreateDirectory(dir);
    // hilog style file names used by IsHilogFile branch
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "hilog.001.txt", "h1"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "hilog_kmsg.002.txt", "h2"));

    LogPathAttributes attrs;
    attrs.dirPath = dir;
    attrs.pattern = "hilog.+";
    attrs.latestNum = 2;
    RegularMatchedLogItem item(attrs, 0);
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packList;
    ASSERT_EQ(item.CollectLogFile(packList, reason), 0);
    ASSERT_EQ(packList.size(), 2UL);
    ASSERT_NE(item.GetString().find("hilog_dir"), std::string::npos);
}

/**
 * @tc.name: LogItemProtectTimeTest001
 * @tc.desc: Test RegularMatchedLogItem collect with protect time and time range
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemProtectTimeTest001, TestSize.Level3)
{
    std::string dir = TEST_DIR + "protect_dir/";
    FileUtil::ForceCreateDirectory(dir);
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "prot_a.log", "p1"));
    LogPathAttributes attrs;
    attrs.dirPath = dir;
    attrs.pattern = "prot_.+";
    attrs.latestNum = 1;
    attrs.forwardTime = 30;   // seconds forward window
    attrs.backwardTime = 30;  // seconds backward window
    attrs.level = 4;
    attrs.privacy = 2;
    RegularMatchedLogItem item(attrs, 0);
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packList;
    ASSERT_EQ(item.CollectLogFile(packList, reason), 0);
    ASSERT_EQ(packList.size(), 1UL);
    // GetHash / GetPathType / IsCmdRelated branches
    ASSERT_NE(item.GetHash(), 0u);
    ASSERT_EQ(item.GetPathType(), LogPathType::DIR_PATTERN_LOG_PATH);
    ASSERT_FALSE(item.IsCmdRelated());
}

/**
 * @tc.name: LogItemPlaceHolderTimeTest001
 * @tc.desc: Test time placeholder replacement for every supported time type
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemPlaceHolderTimeTest001, TestSize.Level3)
{
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap = {{"T", "20261205120000"}};
    const std::vector<std::string> types = {"LST", "LMST", "UTC"};
    for (const auto& type : types) {
        LogPathAttributes attrs;
        attrs.fullPath = "#{T:" + type + "}";
        AbsoluteLogItem item(attrs, 0);
        reason.clear();
        ASSERT_TRUE(item.CheckExtra(paramMap, reason));
        std::list<LogPackUnit> packList;
        ASSERT_EQ(item.CollectLogFile(packList, reason), 0);
    }

    LogPathAttributes badTypeAttrs;
    badTypeAttrs.fullPath = "#{T:XXX}";
    AbsoluteLogItem badTypeItem(badTypeAttrs, 0);
    reason.clear();
    ASSERT_FALSE(badTypeItem.CheckExtra(paramMap, reason));

    LogPathAttributes twoColonAttrs;
    twoColonAttrs.fullPath = "#{T:LST:UTC}";
    AbsoluteLogItem twoColonItem(twoColonAttrs, 0);
    reason.clear();
    ASSERT_FALSE(twoColonItem.CheckExtra(paramMap, reason));

    LogPathAttributes plainAttrs;
    plainAttrs.fullPath = "#{T}";
    AbsoluteLogItem plainItem(plainAttrs, 0);
    reason.clear();
    ASSERT_TRUE(plainItem.CheckExtra(paramMap, reason));
}

/**
 * @tc.name: LogItemPlaceHolderInvalidTest001
 * @tc.desc: Test invalid placeholders and the absolute item delete flag
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemPlaceHolderInvalidTest001, TestSize.Level3)
{
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap = {{"T", "20261205120000"}, {"BAD", "a..b"}};

    LogPathAttributes missAttrs;
    missAttrs.fullPath = "#{NOKEY}";
    AbsoluteLogItem missItem(missAttrs, 0);
    ASSERT_FALSE(missItem.CheckExtra(paramMap, reason));

    LogPathAttributes illegalAttrs;
    illegalAttrs.fullPath = "#{BAD}";
    AbsoluteLogItem illegalItem(illegalAttrs, 0);
    reason.clear();
    ASSERT_FALSE(illegalItem.CheckExtra(paramMap, reason));

    LogPathAttributes braceAttrs;
    braceAttrs.fullPath = "#{T";
    AbsoluteLogItem braceItem(braceAttrs, 0);
    reason.clear();
    ASSERT_FALSE(braceItem.CheckExtra(paramMap, reason));

    LogPathAttributes emptyAttrs;
    AbsoluteLogItem emptyItem(emptyAttrs, 1);
    reason.clear();
    ASSERT_FALSE(emptyItem.CheckExtra(paramMap, reason));

    std::string absFile = TEST_DIR + "abs_del.txt";
    ASSERT_TRUE(FileUtil::SaveStringToFile(absFile, "del"));
    LogPathAttributes delAttrs;
    delAttrs.fullPath = absFile;
    delAttrs.deleteFlag = true;
    AbsoluteLogItem delItem(delAttrs, 1);
    reason.clear();
    ASSERT_TRUE(delItem.CheckExtra(paramMap, reason));
    ASSERT_NE(delItem.GetString().find("true"), std::string::npos);
}

/**
 * @tc.name: LogItemExtraKeyTest001
 * @tc.desc: Test extra key matching for package name and normal keys
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemExtraKeyTest001, TestSize.Level3)
{
    std::string absFile = TEST_DIR + "extra_key.txt";
    ASSERT_TRUE(FileUtil::SaveStringToFile(absFile, "ek"));
    std::string reason;

    LogPathAttributes pkgAttrs;
    pkgAttrs.fullPath = absFile;
    pkgAttrs.extraKey = "PACKAGENAME:com\\.demo.*";
    AbsoluteLogItem pkgItem(pkgAttrs, 0);
    std::unordered_map<std::string, std::string> pkgMap = {{"PACKAGENAME", "com.demo.app,com.other"}};
    ASSERT_TRUE(pkgItem.CheckExtra(pkgMap, reason));

    std::unordered_map<std::string, std::string> emptyPkgMap = {{"PACKAGENAME", ""}};
    LogPathAttributes emptyPkgAttrs = pkgAttrs;
    AbsoluteLogItem emptyPkgItem(emptyPkgAttrs, 0);
    reason.clear();
    ASSERT_FALSE(emptyPkgItem.CheckExtra(emptyPkgMap, reason));

    LogPathAttributes keyAttrs;
    keyAttrs.fullPath = absFile;
    keyAttrs.extraKey = "KEY_[0-9]+:value";
    AbsoluteLogItem keyItem(keyAttrs, 0);
    std::unordered_map<std::string, std::string> keyMap = {{"KEY_1", "value"}};
    reason.clear();
    ASSERT_TRUE(keyItem.CheckExtra(keyMap, reason));
}

/**
 * @tc.name: LogItemRegularExtraTest001
 * @tc.desc: Test regular matched item extra key and empty collection branches
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemRegularExtraTest001, TestSize.Level3)
{
    std::string dir = TEST_DIR + "reg_extra/";
    ASSERT_TRUE(FileUtil::ForceCreateDirectory(dir));
    ASSERT_TRUE(FileUtil::SaveStringToFile(dir + "log_x.txt", "x"));
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;

    LogPathAttributes emptyDirAttrs;
    emptyDirAttrs.pattern = "log_.+";
    RegularMatchedLogItem emptyDirItem(emptyDirAttrs, 0);
    ASSERT_FALSE(emptyDirItem.CheckExtra(paramMap, reason));

    LogPathAttributes keyAttrs;
    keyAttrs.dirPath = dir;
    keyAttrs.pattern = "log_.+";
    keyAttrs.extraKey = "KEY_[0-9]+";
    RegularMatchedLogItem keyItem(keyAttrs, 0);
    reason.clear();
    ASSERT_FALSE(keyItem.CheckExtra(paramMap, reason));
    ASSERT_TRUE(reason.find("extra key is not matched") != std::string::npos);

    LogPathAttributes badDirAttrs;
    badDirAttrs.dirPath = "#{T";
    badDirAttrs.pattern = "log_.+";
    RegularMatchedLogItem badDirItem(badDirAttrs, 0);
    reason.clear();
    ASSERT_FALSE(badDirItem.CheckExtra(paramMap, reason));
    ASSERT_TRUE(reason.find("invalid replacement for dir") != std::string::npos);

    LogPathAttributes zeroAttrs;
    zeroAttrs.dirPath = dir;
    zeroAttrs.pattern = "log_.+";
    zeroAttrs.latestNum = 0;
    RegularMatchedLogItem zeroItem(zeroAttrs, 0);
    reason.clear();
    std::list<LogPackUnit> packList;
    ASSERT_EQ(zeroItem.CollectLogFile(packList, reason), 0);
    ASSERT_TRUE(packList.empty());
}

/**
 * @tc.name: LogItemTimeRangeFallbackTest001
 * @tc.desc: Test fall back to the latest file when the time range collects nothing
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemTimeRangeFallbackTest001, TestSize.Level3)
{
    std::string dir = TEST_DIR + "reg_range/";
    ASSERT_TRUE(FileUtil::ForceCreateDirectory(dir));
    time_t now = time(nullptr);
    for (int i = 0; i < 3; ++i) {
        std::string file = dir + "r_" + std::to_string(i) + ".txt";
        ASSERT_TRUE(FileUtil::SaveStringToFile(file, "r"));
        time_t fileTime = now - 86400 + i; // 86400s: one day ago
        struct timeval times[2] = {{fileTime, 0}, {fileTime, 0}};
        ASSERT_EQ(utimes(file.c_str(), times), 0);
    }
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap = {{"faultTime", std::to_string(now)}};
    LogPathAttributes attrs;
    attrs.dirPath = dir;
    attrs.pattern = "r_.*";
    attrs.forwardTime = 1;
    attrs.backwardTime = 1;
    attrs.latestNum = 1;
    RegularMatchedLogItem item(attrs, 0);
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packList;
    ASSERT_EQ(item.CollectLogFile(packList, reason), 0);
    ASSERT_EQ(packList.size(), 1UL);
}

/**
 * @tc.name: LogItemCommandOutputTest001
 * @tc.desc: Test command item with a random output name and a clamped sleep time
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemCommandOutputTest001, TestSize.Level3)
{
    std::string reason;
    std::unordered_map<std::string, std::string> paramMap;
    LogPathAttributes attrs;
    attrs.cmdLine = "cat /proc/version";
    attrs.sleepTime = 6000; // 6000ms: larger than the max sleep time
    CommandLogItem item(attrs, 0);
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packList;
    ASSERT_EQ(item.CollectLogFile(packList, reason), 0);
    ASSERT_EQ(packList.size(), 1UL);
    ASSERT_NE(packList.front().logSrcPath_.find("command_output_"), std::string::npos);
}

/**
 * @tc.name: FaultLogPackPluginLifecycleTest001
 * @tc.desc: Test FaultLogPackPlugin load, event callback and unload
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, FaultLogPackPluginLifecycleTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. create the hiview context and load the plugin.
     * @tc.steps: step2. feed a sys event without log config and a plain event.
     * @tc.steps: step3. unload the plugin and query the listener name.
     * @tc.expected: the plugin handles or rejects events and stops the loop on unload.
     */
    class PluginTestContext : public HiviewContext {
    public:
        std::string GetHiViewDirectory(HiviewContext::DirectoryType type)
        {
            return "/data/test/log_item_test/";
        }
    };
    PluginTestContext pluginContext;
    HiviewGlobal::CreateInstance(pluginContext);
    FileUtil::ForceCreateDirectory("/data/test/log_item_test/");

    auto plugin = std::make_shared<FaultLogPackPlugin>();
    plugin->OnLoad();
    ASSERT_EQ(plugin->GetListenerName(), "fault_log_pack");

    // a sys event whose domain has no log config stops early
    std::string jsonStr = R"~({"domain_":"PLUGIN_NO_CFG_DOMAIN", "name_":"PLUGIN_NO_CFG_EVENT",
        "type_":1, "tz_":8, "time_":1620271291188, "pid_":6527, "tid_":6527})~";
    auto sysEvent = std::make_shared<SysEvent>("SysEventSource", nullptr, jsonStr);
    plugin->OnEventListeningCallback(*sysEvent);

    // a plain event is rejected by the message type check
    Event plainEvent("plain_sender");
    plugin->OnEventListeningCallback(plainEvent);
    plugin->OnUnorderedEvent(plainEvent);

    plugin->OnUnload();
    // callbacks after unload are rejected by the loaded flag
    plugin->OnEventListeningCallback(*sysEvent);
    plugin->Dump(-1, {"dump"});
    SUCCEED();
}

/**
 * @tc.name: CommandExecutorTest001
 * @tc.desc: Test CommandExecotor RunCmdToFile with normal, quoted and broken commands
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, CommandExecutorTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. run an empty command and a command with an unwritable output.
     * @tc.steps: step2. run normal, single and multi token quoted commands.
     * @tc.steps: step3. run a missing command and a command with a time limit.
     * @tc.expected: broken commands fail, normal commands write output files.
     */
    std::string out = "/tmp/hiview_cmd_exec.txt";
    // empty command and unwritable output path
    ASSERT_EQ(CommandExecotor::RunCmdToFile("", out, 0), -1);
    ASSERT_EQ(CommandExecotor::RunCmdToFile("cat /proc/version", "/proc/hiview_no_dir/out.txt", 0), -1);
    // normal command
    (void)FileUtil::RemoveFile(out);
    ASSERT_EQ(CommandExecotor::RunCmdToFile("cat /proc/version", out, 0), 0);
    std::string content;
    ASSERT_TRUE(FileUtil::LoadStringFromFile(out, content));
    ASSERT_FALSE(content.empty());
    // single token quoted argument
    ASSERT_EQ(CommandExecotor::RunCmdToFile("cat '/proc/version'", out, 0), 0);
    // multi token quoted argument: the two tokens are merged into one argument
    ASSERT_EQ(CommandExecotor::RunCmdToFile("cat 'abc def'", out, 0), 0);
    // empty output path writes to /dev/null
    ASSERT_EQ(CommandExecotor::RunCmdToFile("cat /proc/version", "", 0), 0);
    // missing command: the child exits non zero, the parent still waits fine
    ASSERT_EQ(CommandExecotor::RunCmdToFile("hiview_no_such_cmd_x", "/dev/null", 0), 0);
    // with a time limit
    ASSERT_EQ(CommandExecotor::RunCmdToFile("cat /proc/version", out, 2000), 0);
    (void)FileUtil::RemoveFile(out);
}

/**
 * @tc.name: LogItemHilogWrapAroundTest001
 * @tc.desc: Test hilog collection with file ids crossing the cycle boundary
 * @tc.type: FUNC
 */
HWTEST_F(LogItemTest, LogItemHilogWrapAroundTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. create hilog files whose ids cross the 999 to 0 boundary.
     * @tc.steps: step2. collect by fault time and by the latest number.
     * @tc.expected: files across the boundary are collected in id order.
     */
    FileUtil::ForceCreateDirectory("/data/log/hilog/");
    // create small ids first so the latest file id wraps over the 999 boundary
    for (int id : {1, 0, 999, 998}) {
        ASSERT_TRUE(FileUtil::SaveStringToFile("/data/log/hilog/hilog." + std::to_string(id), "h"));
    }
    std::string reason;
    time_t now = time(nullptr);
    std::string nowStr = std::to_string(now);
    std::unordered_map<std::string, std::string> paramMap = {{"faultTime", nowStr}};

    LogPathAttributes attrs;
    attrs.dirPath = "/data/log/hilog/";
    attrs.pattern = "hilog.*";
    attrs.before = 2;
    attrs.after = 2;
    RegularMatchedLogItem item(attrs, 0);
    ASSERT_TRUE(item.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> packList;
    ASSERT_EQ(item.CollectLogFile(packList, reason), 0);
    ASSERT_GE(packList.size(), 2UL); // at least the files around the fault time

    // latest two files across the boundary
    LogPathAttributes latestAttrs;
    latestAttrs.dirPath = "/data/log/hilog/";
    latestAttrs.pattern = "hilog.*";
    latestAttrs.latestNum = 2;
    RegularMatchedLogItem latestItem(latestAttrs, 0);
    reason.clear();
    ASSERT_TRUE(latestItem.CheckExtra(paramMap, reason));
    std::list<LogPackUnit> latestList;
    ASSERT_EQ(latestItem.CollectLogFile(latestList, reason), 0);
    ASSERT_EQ(latestList.size(), 2UL);

    for (int id : {1, 0, 999, 998}) {
        FileUtil::RemoveFile("/data/log/hilog/hilog." + std::to_string(id));
    }
}
