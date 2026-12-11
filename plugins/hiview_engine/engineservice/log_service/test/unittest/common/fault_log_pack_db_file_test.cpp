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

#include <fstream>
#include <gtest/gtest.h>

#include "fault_log_pack_common_define.h"
#include "fault_log_pack_db_file.h"
#include "file_util.h"
#include "hiview_db_util.h"
#include "json/json.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
constexpr char TEST_DIR[] = "/data/test/flp_db/";
constexpr char NON_EXIST_DIR[] = "/data/test/flp_db_nonexist/";
constexpr char DB_FILE_NAME_PRE[] = "fault_log_pack_";
constexpr char OTHER_DB_FILE[] = "/data/test/flp_db/other_pack.db";

// 与 FaultLogPackDbFile::Init 内部拼接规则一致, 用于预先构造坏文件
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

Json::Value ReadDbRoot(const std::string& path)
{
    Json::Value root;
    std::ifstream fin(path, std::ifstream::binary);
    if (!fin.is_open()) {
        return root;
    }
    Json::CharReaderBuilder builder;
    JSONCPP_STRING errs;
    parseFromStream(builder, fin, &root, &errs);
    return root;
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
 * @tc.desc: Init with valid dir, create db file and reload
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(FaultLogPackDbFileTest, FaultLogPackDbFileTest002, TestSize.Level3)
{
    // covered chain functions: Init (Load open failed -> new records -> Save ok),
    // Init (Load succeed -> return db path)
    auto dbPath = FaultLogPackDbFile::Init(TEST_DIR);
    ASSERT_NE(dbPath, "");
    ASSERT_NE(dbPath.find(DB_FILE_NAME_PRE), std::string::npos);
    ASSERT_TRUE(FileUtil::FileExists(dbPath));
    // second init loads the existing file and returns the same path
    ASSERT_EQ(FaultLogPackDbFile::Init(TEST_DIR), dbPath);
}

/**
 * @tc.name: FaultLogPackDbFileTest003
 * @tc.desc: Init with corrupted db file (invalid json / non-object root)
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(FaultLogPackDbFileTest, FaultLogPackDbFileTest003, TestSize.Level3)
{
    // covered chain functions: Load (parse failed), Load (root is not object)
    auto dbPath = GetDbPath();
    // invalid json content: Load parse failed -> Init recreates the db file
    ASSERT_TRUE(FileUtil::SaveStringToFile(dbPath, "not-json{{"));
    ASSERT_NE(FaultLogPackDbFile::Init(TEST_DIR), "");
    auto root = ReadDbRoot(dbPath);
    ASSERT_TRUE(root.isObject());
    ASSERT_TRUE(root["records"].isArray());
    ASSERT_EQ(root["records"].size(), 0); // 0: no record yet

    // non-object root: Load returns false -> Init recreates the db file
    ASSERT_TRUE(FileUtil::SaveStringToFile(dbPath, "[1, 2]"));
    ASSERT_NE(FaultLogPackDbFile::Init(TEST_DIR), "");
    root = ReadDbRoot(dbPath);
    ASSERT_TRUE(root.isObject());
    ASSERT_TRUE(root["records"].isArray());
}

/**
 * @tc.name: FaultLogPackDbFileTest004
 * @tc.desc: Replace with invalid db path or empty event id
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(FaultLogPackDbFileTest, FaultLogPackDbFileTest004, TestSize.Level3)
{
    // covered chain functions: Replace (dbFilePath empty / eventId empty)
    auto dbPath = FaultLogPackDbFile::Init(TEST_DIR);
    ASSERT_NE(dbPath, "");
    FaultLogPack::FaultLogPackData data = BuildPackData("event_004", 100); // 100: test file size
    // invalid params: no side effect, no crash
    FaultLogPackDbFile::Replace("", data);
    FaultLogPack::FaultLogPackData emptyIdData = BuildPackData("", 100); // 100: test file size
    FaultLogPackDbFile::Replace(dbPath, emptyIdData);
    auto root = ReadDbRoot(dbPath);
    ASSERT_EQ(root["records"].size(), 0); // 0: no record appended
}

/**
 * @tc.name: FaultLogPackDbFileTest005
 * @tc.desc: Replace appends new record and updates existing record by event id
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(FaultLogPackDbFileTest, FaultLogPackDbFileTest005, TestSize.Level3)
{
    // covered chain functions: Replace (Load ok, append, FindRecordIndex hit -> update)
    auto dbPath = FaultLogPackDbFile::Init(TEST_DIR);
    ASSERT_NE(dbPath, "");

    FaultLogPack::FaultLogPackData dataA = BuildPackData("event_005_a", 50); // 50: test file size
    FaultLogPackDbFile::Replace(dbPath, dataA);
    FaultLogPack::FaultLogPackData dataB = BuildPackData("event_005_b", 60); // 60: test file size
    FaultLogPackDbFile::Replace(dbPath, dataB);
    // same event id: record is updated in place
    FaultLogPack::FaultLogPackData dataA2 = BuildPackData("event_005_a", 120); // 120: updated file size
    dataA2.reason = 3; // 3: AFTER_PACKING_CHECK_FAILED
    FaultLogPackDbFile::Replace(dbPath, dataA2);

    auto root = ReadDbRoot(dbPath);
    ASSERT_TRUE(root["records"].isArray());
    ASSERT_EQ(root["records"].size(), 2); // 2: one for each distinct event id
    bool foundUpdated = false;
    for (Json::ArrayIndex i = 0; i < root["records"].size(); ++i) {
        if (root["records"][i]["event_id"].asString() == "event_005_a") {
            foundUpdated = true;
            ASSERT_EQ(root["records"][i]["file_size"].asInt64(), 120); // 120: updated file size
            ASSERT_EQ(root["records"][i]["reason"].asInt(), 3); // 3: AFTER_PACKING_CHECK_FAILED
        }
    }
    ASSERT_TRUE(foundUpdated);
}

/**
 * @tc.name: FaultLogPackDbFileTest006
 * @tc.desc: Replace with non-existent db file, non-array records and save failure
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(FaultLogPackDbFileTest, FaultLogPackDbFileTest006, TestSize.Level3)
{
    // covered chain functions: Replace (Load failed -> new records),
    // Replace (records is not array -> reset), Replace (Save failed)
    // 1. db file not exist: Load open failed -> create records and append
    FileUtil::RemoveFile(OTHER_DB_FILE);
    FaultLogPack::FaultLogPackData dataC = BuildPackData("event_006_c", 70); // 70: test file size
    FaultLogPackDbFile::Replace(OTHER_DB_FILE, dataC);
    auto root = ReadDbRoot(OTHER_DB_FILE);
    ASSERT_TRUE(root["records"].isArray());
    ASSERT_EQ(root["records"].size(), 1); // 1: appended record

    // 2. records field is not array: reset to array and append
    ASSERT_TRUE(FileUtil::SaveStringToFile(OTHER_DB_FILE, R"~({"records": 5})~"));
    FaultLogPack::FaultLogPackData dataD = BuildPackData("event_006_d", 80); // 80: test file size
    FaultLogPackDbFile::Replace(OTHER_DB_FILE, dataD);
    root = ReadDbRoot(OTHER_DB_FILE);
    ASSERT_TRUE(root["records"].isArray());
    ASSERT_EQ(root["records"].size(), 1); // 1: appended record

    // 3. save failure (dir not exist): only log error, no crash
    FaultLogPack::FaultLogPackData dataE = BuildPackData("event_006_e", 90); // 90: test file size
    FaultLogPackDbFile::Replace(std::string(NON_EXIST_DIR) + "x.db", dataE);
    SUCCEED();
}
