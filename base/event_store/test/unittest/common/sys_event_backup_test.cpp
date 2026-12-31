/*
 * Copyright (c) 2024-2026 Huawei Device Co., Ltd.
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
#include <iostream>

#include "file_util.h"
#include "hiview_platform.h"
#include "hiview_zip_util.h"
#include "sys_event_backup.h"
#include "sys_event_dao.h"
#include "sys_event_sequence_mgr.h"

namespace OHOS::HiviewDFX {
namespace EventStore {
using namespace testing::ext;
namespace {
const std::string BACKUP_DIR = "/data/test/backup/";
const std::string RESTORE_DIR = "/data/test/restore/";
}

class SysEventBackupTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp();
    void TearDown();
};

void SysEventBackupTest::SetUpTestCase()
{
    OHOS::HiviewDFX::HiviewPlatform &platform = HiviewPlatform::GetInstance();
    std::string configDir("/data/test/test_data/hiview_platform_config");
    if (!platform.InitEnvironment(configDir)) {
        std::cout << "fail to init environment" << std::endl;
    } else {
        std::cout << "init environment successful" << std::endl;
    }
}

void SysEventBackupTest::TearDownTestCase()
{
}

void SysEventBackupTest::SetUp()
{
    FileUtil::ForceCreateDirectory(BACKUP_DIR);
    FileUtil::ForceCreateDirectory(RESTORE_DIR);
    // remove domain dirs left by other suites or previous runs to keep the test repeatable
    std::string databaseDir(SysEventDao::GetDatabaseDir());
    std::vector<std::string> domainDirs;
    FileUtil::GetDirDirs(databaseDir, domainDirs);
    for (auto& domainDir : domainDirs) {
        FileUtil::ForceRemoveDirectory(domainDir);
    }
}

void SysEventBackupTest::TearDown()
{
}

/**
 * @tc.name: SysEventBackupTest001
 * @tc.desc: test for backup
 * @tc.type: FUNC
 * @tc.require: issueI9S20W
 */
HWTEST_F(SysEventBackupTest, SysEventBackupTest001, TestSize.Level1)
{
    // covered chain functions: Backup Restore SysEventDatabase GetQueryFiles HiviewZipUnit AddFileInZip

    SysEventBackup backup("");
    ASSERT_FALSE(backup.Backup());
}

/**
 * @tc.name: SysEventBackupTest002
 * @tc.desc: test for backup
 * @tc.type: FUNC
 * @tc.require: issueI9S20W
 */
HWTEST_F(SysEventBackupTest, SysEventBackupTest002, TestSize.Level1)
{
    SysEventBackup backup(BACKUP_DIR);

    std::string databaseDir(SysEventDao::GetDatabaseDir());
    FileUtil::RemoveFile(databaseDir + SEQ_PERSISTS_FILE_NAME);
    FileUtil::RemoveFile(databaseDir + SEQ_PERSISTS_BACKUP_FILE_NAME);

    // seq id file not exists
    ASSERT_FALSE(backup.Backup());

    // seq id file exists, but no event db files
    ASSERT_TRUE(!databaseDir.empty() && FileUtil::FileExists(databaseDir));
    FileUtil::CreateFile(databaseDir + SEQ_PERSISTS_FILE_NAME);
    ASSERT_FALSE(backup.Backup());
    FileUtil::CreateFile(databaseDir + SEQ_PERSISTS_BACKUP_FILE_NAME);
    ASSERT_FALSE(backup.Backup());

    FileUtil::ForceCreateDirectory(databaseDir + "RELIABILITY");
    FileUtil::CreateFile(databaseDir + "RELIABILITY/APP_FREEZE-1-CRITICAL-59179.db");
    FileUtil::SaveStringToFile(databaseDir + "RELIABILITY/CPP_CRASH-1-CRITICAL-39179.db", "test_content");
    ASSERT_TRUE(backup.Backup());
    ASSERT_TRUE(FileUtil::FileExists(BACKUP_DIR + "sysevent.zip"));
    ASSERT_FALSE(FileUtil::FileExists(BACKUP_DIR + "sysevent_tmp.zip"));
    ASSERT_FALSE(FileUtil::FileExists(BACKUP_DIR + "sysevent.zip.bak"));

    // seq id file exists, no need restore
    ASSERT_FALSE(backup.Restore(RESTORE_DIR));

    // backup file exists, but restore dir not exists
    FileUtil::RemoveFile(databaseDir + SEQ_PERSISTS_FILE_NAME);
    FileUtil::RemoveFile(databaseDir + SEQ_PERSISTS_BACKUP_FILE_NAME);
    ASSERT_TRUE(backup.Restore(RESTORE_DIR));

    // backup file and restore dir both exist
    FileUtil::ForceCreateDirectory(RESTORE_DIR);
    ASSERT_TRUE(backup.Restore(RESTORE_DIR));
    ASSERT_TRUE(FileUtil::FileExists(RESTORE_DIR + SEQ_PERSISTS_FILE_NAME));
    ASSERT_TRUE(FileUtil::FileExists(RESTORE_DIR + SEQ_PERSISTS_BACKUP_FILE_NAME));
}

/**
 * @tc.name: SysEventBackupTest003
 * @tc.desc: test backup skip branches, restore failures and database clear
 * @tc.type: FUNC
 * @tc.require: issueI9S20W
 */
HWTEST_F(SysEventBackupTest, SysEventBackupTest003, TestSize.Level1)
{
    // covered chain functions: GetEventTypeFromFileName, Backup skip arms, Restore unzip/seq arms,
    // GetClearMap, Clear, ClearCache
    SysEventBackup backup(BACKUP_DIR);
    std::string databaseDir(SysEventDao::GetDatabaseDir());
    FileUtil::RemoveFile(databaseDir + SEQ_PERSISTS_FILE_NAME);
    FileUtil::RemoveFile(databaseDir + SEQ_PERSISTS_BACKUP_FILE_NAME);
    FileUtil::ForceCreateDirectory(databaseDir + "COVBDOM");
    FileUtil::CreateFile(databaseDir + "COVBDOM/COVBEV-1-CRITICAL-101.db");
    FileUtil::CreateFile(databaseDir + "COVBDOM/COVBEV-3-CRITICAL-102.db");
    FileUtil::CreateFile(databaseDir + "COVBDOM/junk.db");
    // domain dirs exist but no seq file
    ASSERT_FALSE(backup.Backup());
    // seq file exists but seq backup file is missing
    FileUtil::CreateFile(databaseDir + SEQ_PERSISTS_FILE_NAME);
    ASSERT_FALSE(backup.Backup());
    // non-fault type and invalid name files are skipped during backup
    FileUtil::CreateFile(databaseDir + SEQ_PERSISTS_BACKUP_FILE_NAME);
    ASSERT_TRUE(backup.Backup());

    // garbage zip content makes the unzip fail
    FileUtil::RemoveFile(databaseDir + SEQ_PERSISTS_FILE_NAME);
    FileUtil::RemoveFile(databaseDir + SEQ_PERSISTS_BACKUP_FILE_NAME);
    FileUtil::RemoveFile(RESTORE_DIR + SEQ_PERSISTS_FILE_NAME);
    FileUtil::RemoveFile(RESTORE_DIR + SEQ_PERSISTS_BACKUP_FILE_NAME);
    FileUtil::SaveStringToFile(BACKUP_DIR + "sysevent.zip", "not a zip content");
    ASSERT_FALSE(backup.Restore(RESTORE_DIR));

    // valid zip without the seq file inside
    {
        HiviewZipUnit zipUnit(BACKUP_DIR + "sysevent.zip");
        zipUnit.AddFileInZip(databaseDir + "COVBDOM/COVBEV-1-CRITICAL-101.db",
            ZipFileLevel::KEEP_NONE_PARENT_PATH);
    }
    ASSERT_FALSE(backup.Restore(RESTORE_DIR));

    // more files than the configured max number enter the limit queue during clear
    for (int i = 0; i < 12; i++) {
        FileUtil::CreateFile(databaseDir + "COVBDOM/COVBEV-1-CRITICAL-2" + std::to_string(i) + ".db");
    }
    SysEventDao::Clear();
    SUCCEED();
}
}
}
