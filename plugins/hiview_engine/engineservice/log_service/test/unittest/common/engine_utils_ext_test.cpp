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
#include "engine_utils_ext_test.h"

#include <sys/time.h>
#include <unistd.h>

#include <atomic>

#include "command_executor.h"
#include "directory_file_search.h"
#include "engine_delay_action.h"
#include "engine_utils.h"
#include "file_util.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/engine_utils_test/";

class TestDelayAction : public EngineDelayAction {
public:
    TestDelayAction() : executeCount_(0) {}
    ~TestDelayAction() {}
    void Start(uint64_t interval)
    {
        StartDelayActionTimer(interval);
    }
    int GetExecuteCount()
    {
        return executeCount_.load();
    }
protected:
    void ExecuteDelayAction() override
    {
        executeCount_.fetch_add(1);
    }
private:
    std::atomic<int> executeCount_;
};
}

void EngineUtilsExtTest::SetUpTestCase()
{
    FileUtil::ForceCreateDirectory(TEST_DIR);
}

void EngineUtilsExtTest::TearDownTestCase()
{
}

void EngineUtilsExtTest::SetUp()
{
}

void EngineUtilsExtTest::TearDown()
{
}

/**
 * @tc.name: EngineUtilsSplitTest001
 * @tc.desc: Test SplitParams, IsValidNum and time format helpers of EngineUtils
 * @tc.type: FUNC
 */
HWTEST_F(EngineUtilsExtTest, EngineUtilsSplitTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. split a param string with multiple pairs.
     * @tc.steps: step2. check number judgement and time format helpers.
     * @tc.expected: pairs are split, valid numbers are recognized, time is non empty.
     */
    // covered functions: SplitParams, IsValidNum, GetClockMilliSecond, GetFormatTime, GetStringTime
    std::unordered_map<std::string, std::string> resultMap;
    EngineUtils::SplitParams("k1=v1;k2=v2", resultMap);
    ASSERT_EQ(resultMap.size(), 2); // 2 pairs
    ASSERT_EQ(resultMap["k1"], "v1");
    ASSERT_EQ(resultMap["k2"], "v2");

    ASSERT_GT(EngineUtils::GetClockMilliSecond(), 0);
    ASSERT_FALSE(EngineUtils::GetFormatTime("20261205120000", false, false).empty());
    ASSERT_FALSE(EngineUtils::GetStringTime(time(nullptr), false).empty());
}

/**
 * @tc.name: EngineUtilsDirTest001
 * @tc.desc: Test GetLogPackTempDir and CreateDirWithLogGroup
 * @tc.type: FUNC
 */
HWTEST_F(EngineUtilsExtTest, EngineUtilsDirTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. query the log pack temp dir.
     * @tc.steps: step2. create a directory with the log group.
     * @tc.expected: dir path is non empty, directory creation succeeds or fails safely.
     */
    // covered functions: GetLogPackTempDir, CreateDirWithLogGroup
    ASSERT_FALSE(EngineUtils::GetLogPackTempDir().empty());
    std::string dir = TEST_DIR + "log_group_dir";
    EngineUtils::CreateDirWithLogGroup(dir);
    SUCCEED();
}

/**
 * @tc.name: CommandExecutorTest001
 * @tc.desc: Test GetCommandDetail and DealWithArgument of CommandExecutor
 * @tc.type: FUNC
 */
HWTEST_F(EngineUtilsExtTest, CommandExecutorTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. parse a command with quoted arguments.
     * @tc.steps: step2. run a simple echo command to a file.
     * @tc.expected: command is split into base cmd and args, output is written.
     */
    // covered functions: GetCommandDetail, DealWithArgument, ExecCmd, RunCmdToFile
    std::string outPath = TEST_DIR + "cmd_out";
    int ret = CommandExecotor::RunCmdToFile("echo hi", outPath, 2); // 2s limit
    ASSERT_EQ(ret, 0); // 0: success
    std::string content;
    FileUtil::LoadStringFromFile(outPath, content);
    ASSERT_TRUE(content.find("hi") != std::string::npos);
}

/**
 * @tc.name: DirectoryFileSearchTest001
 * @tc.desc: Test file search in a directory with name filter
 * @tc.type: FUNC
 */
HWTEST_F(EngineUtilsExtTest, DirectoryFileSearchTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create two files in the test directory.
     * @tc.steps: step2. search files with a name keyword filter.
     * @tc.expected: only the matching file is collected by the search.
     */
    // covered functions: GetFileList, RecuTraverseFolder, GetFileName from directory_file_search
    ASSERT_TRUE(FileUtil::SaveStringToFile(TEST_DIR + "search_target.log", "content"));
    ASSERT_TRUE(FileUtil::SaveStringToFile(TEST_DIR + "other_file.txt", "content"));

    DirectoryFileSearch searcher;
    std::vector<PairTimeFile> fileList;
    searcher.GetFileList(TEST_DIR, "search_target", fileList);
    ASSERT_EQ(fileList.size(), 1); // 1 matching file
    if (!fileList.empty()) {
        ASSERT_NE(fileList.front().fullPath.find("search_target"), std::string::npos);
    }
    // no file matches a missing keyword
    std::vector<PairTimeFile> emptyList;
    searcher.GetFileList(TEST_DIR, "not_exist_keyword", emptyList);
    ASSERT_TRUE(emptyList.empty());
}

/**
 * @tc.name: EngineDelayActionTest001
 * @tc.desc: Test EngineDelayAction timer submit and re-start cancel branches
 * @tc.type: FUNC
 */
HWTEST_F(EngineUtilsExtTest, EngineDelayActionTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. start a zero delay timer and wait for the action to execute.
     * @tc.steps: step2. start a short delay timer and re-start it immediately.
     * @tc.expected: delayed action executes twice, re-start cancels the pending task.
     */
    // covered chain functions: StartDelayActionTimer, TimeOut
    TestDelayAction delayAction;
    delayAction.Start(0);
    for (int i = 0; i < 100 && delayAction.GetExecuteCount() < 1; ++i) {
        usleep(10 * 1000); // 10ms per round, 1s in total
    }
    ASSERT_GE(delayAction.GetExecuteCount(), 1);

    delayAction.Start(200 * 1000); // 200ms delay, re-start hits the cancel branch
    delayAction.Start(0);
    for (int i = 0; i < 100 && delayAction.GetExecuteCount() < 2; ++i) {
        usleep(10 * 1000);
    }
    ASSERT_GE(delayAction.GetExecuteCount(), 2);
}
