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

#include <gtest/gtest.h>

#include "fault_log_pack_common_define.h"
#include "fault_log_pack_db_file.h"
#include "file_util.h"
#include "hiview_db_util.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
constexpr char TEST_DIR[] = "/data/test/flp_db/";
constexpr char NON_EXIST_DIR[] = "/data/test/flp_db_nonexist/";
constexpr char DB_FILE_NAME_PRE[] = "fault_log_pack_";

std::string GetDbPath()
{
    return FileUtil::IncludeTrailingPathDelimiter(TEST_DIR) +
        HiviewDbUtil::CreateFileNameByDate(DB_FILE_NAME_PRE);
}

FaultLogPack::FaultLogPackData BuildPackData(const std::string& eventId, int64_t fileSize)
{
    FaultLogPack::FaultLogPackData data("RELIABILITY", "CPPCRASH");
    data.eventId = eventId;
    data.startTime = 1730342638540; // 1730342638540: test start time
    data.endTime = 1730342638600; // 1730342638600: test end time
    data.fileName = eventId + "_NORMAL.zip";
    data.fileSize = fileSize;
    data.reason = 0; // 0: normal reason
    return data;
}
} // namespace

class FaultLogPackDbFileTest : public testing::Test {
public:
    void SetUp()
    {
        FileUtil::ForceCreateDirectory(TEST_DIR);
    }

    void TearDown()
    {
    }
};

/**
 * @tc.name: FaultLogPackDbFileTest001
 * @tc.desc: Init with empty dir or non-existent dir
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(FaultLogPackDbFileTest, FaultLogPackDbFileTest001, TestSize.Level3)
{
    // covered chain functions: FaultLogPackDbFile::Init (dirPath empty / Save failed)
    ASSERT_EQ(FaultLogPackDbFile::Init(""), "");
    ASSERT_EQ(FaultLogPackDbFile::Init(NON_EXIST_DIR), "");
}

/**
 * @tc.name: FaultLogPackDbFileTest002
 * @tc.desc: Storage is temporarily disabled: Init returns empty and Replace has no side effect
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(FaultLogPackDbFileTest, FaultLogPackDbFileTest002, TestSize.Level3)
{
    // covered chain functions: Init (stub), Replace (stub, no file side effect)
    ASSERT_EQ(FaultLogPackDbFile::Init(TEST_DIR), "");
    FaultLogPack::FaultLogPackData data = BuildPackData("event_002", 100); // 100: test file size
    FaultLogPackDbFile::Replace(GetDbPath(), data);
    ASSERT_FALSE(FileUtil::FileExists(GetDbPath()));
}

