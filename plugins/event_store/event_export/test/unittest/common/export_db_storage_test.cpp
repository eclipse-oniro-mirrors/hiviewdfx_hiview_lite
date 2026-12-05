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
#include "export_db_storage_test.h"

#include "export_db_storage.h"
#include "file_util.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/export_db_storage_test/storage/";
}

void ExportDbStorageTest::SetUpTestCase()
{
    FileUtil::ForceCreateDirectory(TEST_DIR);
}

void ExportDbStorageTest::TearDownTestCase()
{
    FileUtil::RemoveFile(TEST_DIR + "event_export_mgr.json");
}

void ExportDbStorageTest::SetUp()
{
}

void ExportDbStorageTest::TearDown()
{
}

/**
 * @tc.name: ExportDbStorageTest001
 * @tc.desc: Test InsertExportDetailRecord and QueryExportDetailRecord round trip
 * @tc.type: FUNC
 */
HWTEST_F(ExportDbStorageTest, ExportDbStorageTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. insert a record into the storage.
     * @tc.steps: step2. query the record and insert the same module again.
     * @tc.expected: record is persisted and duplicate insert is rejected.
     */
    // covered chain functions: InsertExportDetailRecord, QueryExportDetailRecord, InitDbStore
    ExportDbStorage storage(TEST_DIR);
    ExportDetailRecord record("module_a", 10, 100);
    storage.InsertExportDetailRecord(record);

    ExportDetailRecord queryResult;
    storage.QueryExportDetailRecord("module_a", queryResult);
    ASSERT_EQ(queryResult.moduleName, "module_a");
    ASSERT_EQ(queryResult.exportEnabledSeq, 10);
    ASSERT_EQ(queryResult.exportedMaxSeq, 100);

    ExportDetailRecord dup("module_a", 20, 200);
    storage.InsertExportDetailRecord(dup);
    ExportDetailRecord queryResult2;
    storage.QueryExportDetailRecord("module_a", queryResult2);
    ASSERT_EQ(queryResult2.exportEnabledSeq, 10);
    ASSERT_EQ(queryResult2.exportedMaxSeq, 100);

    ExportDbStorage anotherStorage(TEST_DIR);
    ExportDetailRecord queryResult3;
    anotherStorage.QueryExportDetailRecord("module_a", queryResult3);
    ASSERT_EQ(queryResult3.exportedMaxSeq, 100);
}

/**
 * @tc.name: ExportDbStorageTest002
 * @tc.desc: Test UpdateExportEnabledSeq, UpdateExportedMaxSeq and query failure branches
 * @tc.type: FUNC
 */
HWTEST_F(ExportDbStorageTest, ExportDbStorageTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. insert a record and update both seq values.
     * @tc.steps: step2. update and query a missing module and an empty module name.
     * @tc.expected: seq values are updated, failure branches return default record.
     */
    // covered chain functions: UpdateExportEnabledSeq, UpdateExportedMaxSeq, UpdateExportDetailRecordSeq,
    // QueryExportDetailRecord, InsertExportDetailRecord
    ExportDbStorage storage(TEST_DIR);
    ExportDetailRecord record("module_b", 1, 2);
    storage.InsertExportDetailRecord(record);

    ExportDetailRecord updateRecord("module_b", 50, 60);
    storage.UpdateExportEnabledSeq(updateRecord);
    storage.UpdateExportedMaxSeq(updateRecord);
    ExportDetailRecord queryResult;
    storage.QueryExportDetailRecord("module_b", queryResult);
    ASSERT_EQ(queryResult.exportEnabledSeq, 50);
    ASSERT_EQ(queryResult.exportedMaxSeq, 60);

    ExportDetailRecord missing("module_missing", 7, 8);
    storage.UpdateExportEnabledSeq(missing);
    storage.UpdateExportedMaxSeq(missing);
    ExportDetailRecord notFound;
    storage.QueryExportDetailRecord("module_missing", notFound);
    ASSERT_TRUE(notFound.moduleName.empty());
    ASSERT_EQ(notFound.exportEnabledSeq, -1);

    storage.QueryExportDetailRecord("", notFound);
    ASSERT_TRUE(notFound.moduleName.empty());
}
