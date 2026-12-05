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
#include "threshold_guard_test.h"

#include "file_util.h"
#include "hiview_global.h"
#include "traffic_database_helper.h"
#include "threshold_guard.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/threshold_guard_test/";
const std::string WORK_DIR = "/data/test/threshold_guard_test/work/";
const std::string CLOUD_CFG_DIR = "/data/system/hiview/";

class ThresholdContext : public HiviewContext {
public:
    std::string GetHiViewDirectory(HiviewContext::DirectoryType type)
    {
        return WORK_DIR;
    }
};
ThresholdContext g_thresholdContext;
}

void ThresholdGuardTest::SetUpTestCase()
{
    FileUtil::ForceCreateDirectory(TEST_DIR);
    FileUtil::ForceCreateDirectory(WORK_DIR);
}

void ThresholdGuardTest::TearDownTestCase()
{
    FileUtil::RemoveFile(WORK_DIR + "tc_db/traffic_control.db");
}

void ThresholdGuardTest::SetUp()
{
}

void ThresholdGuardTest::TearDown()
{
}

/**
 * @tc.name: ThresholdGuardInitTest001
 * @tc.desc: Test ThresholdGuard Init and CheckTrafficOverflow with default config
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardInitTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create a mock hiview context and init the guard.
     * @tc.steps: step2. check traffic overflow with two different domains.
     * @tc.expected: db file is created and overflow check returns true with zero threshold.
     */
    // covered chain functions: Init, InitDb, InitConfig, LoadBasicConfig, LoadDomainConfig, GetVersionRunMode,
    // CheckTrafficOverflow, CheckWeeklyTrafficOverflow, GetUsedTraffic, ReInitConfig
    HiviewGlobal::CreateInstance(g_thresholdContext);
    ThresholdGuard::GetInstance().Init();
    ASSERT_TRUE(FileUtil::FileExists(WORK_DIR + "tc_db/traffic_control.db"));

    FaultLogPack::FaultLogPackData packData("DEMO_DOMAIN", "DEMO_EVENT");
    ASSERT_TRUE(ThresholdGuard::GetInstance().CheckTrafficOverflow(packData));
    // second call hits the cached traffic overflow domain branch
    ASSERT_TRUE(ThresholdGuard::GetInstance().CheckTrafficOverflow(packData));
    FaultLogPack::FaultLogPackData otherData("OTHER_DOMAIN", "DEMO_EVENT");
    ASSERT_TRUE(ThresholdGuard::GetInstance().CheckTrafficOverflow(otherData));
    ThresholdGuard::GetInstance().ReInitConfig();
}

/**
 * @tc.name: ThresholdGuardNewDayTest001
 * @tc.desc: Test ThresholdGuard db date error and new day traffic branches
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardNewDayTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. init the guard and corrupt db date to zero.
     * @tc.steps: step2. set an old db date and check overflow again.
     * @tc.expected: both error and new day branches return false without crash.
     */
    // covered chain functions: Init, InitDb, InitConfig, CheckTrafficOverflow, HandleDbDateError,
    // HandleNewDayTraffic, ReportDailyTraffic, UpdateDateInDb, GetUsedTraffic, ReportFaultLogPackMaintainInfo,
    // CloseDbAndMoveToUploadPath, MoveDbFilesToUploadDir
    HiviewGlobal::CreateInstance(g_thresholdContext);
    ThresholdGuard::GetInstance().Init();
    FaultLogPack::FaultLogPackData packData("DEMO_DOMAIN", "DEMO_EVENT");

    TrafficDatabaseHelper::GetInstance().UpdateDateInDb(0);
    ASSERT_FALSE(ThresholdGuard::GetInstance().CheckTrafficOverflow(packData));

    TrafficDatabaseHelper::GetInstance().UpdateDateInDb(20200101);
    ASSERT_FALSE(ThresholdGuard::GetInstance().CheckTrafficOverflow(packData));
}

/**
 * @tc.name: ThresholdGuardZipNameTest001
 * @tc.desc: Test ThresholdGuard GenerateFaultZipFileName with and without hashcode
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardZipNameTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. generate zip file name with hashcode and uid.
     * @tc.steps: step2. generate again with an empty hashcode.
     * @tc.expected: name contains domain, event, hashcode and zip suffix.
     */
    // covered chain functions: GenerateFaultZipFileName, CreateDirWithLogGroup
    std::string zipName = ThresholdGuard::GetInstance().GenerateFaultZipFileName(
        "DEMO_DOMAIN", "DEMO_EVENT", "abc123", 100);
    ASSERT_TRUE(zipName.find("FAULT-") != std::string::npos);
    ASSERT_TRUE(zipName.find("DEMO_DOMAIN") != std::string::npos);
    ASSERT_TRUE(zipName.find("DEMO_EVENT") != std::string::npos);
    ASSERT_TRUE(zipName.find("abc123") != std::string::npos);
    ASSERT_TRUE(zipName.find("-U100.zip") != std::string::npos);

    std::string plainName = ThresholdGuard::GetInstance().GenerateFaultZipFileName(
        "DEMO_DOMAIN", "DEMO_EVENT", "", 0);
    ASSERT_TRUE(plainName.find("FAULT-") != std::string::npos);
    ASSERT_TRUE(plainName.find("abc123") == std::string::npos);
    ASSERT_TRUE(plainName.find("-U0.zip") != std::string::npos);
}

/**
 * @tc.name: ThresholdGuardAfterPackingTest001
 * @tc.desc: Test ThresholdGuard CheckAfterPacking with a real zip file and a missing one
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardAfterPackingTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. write a cloud threshold config with a large quota.
     * @tc.steps: step2. pack a real zip file and a missing zip file.
     * @tc.expected: real zip is moved to faultlog dir, missing one reports rename failure.
     */
    // covered chain functions: CheckAfterPacking, GetFaultlogDirByEvent, IsExceededMaxFileSize,
    // IsExceedeRemainTraffic, GetRemainTraffic, UpdateTraffic, RemoveIfOverflow, RemoveFilesOverflow,
    // CollectFilesInfo, InitConfig, LoadBasicConfig, ReInitConfig
    FileUtil::ForceCreateDirectory(CLOUD_CFG_DIR);
    ASSERT_TRUE(FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "hiview_config_version", "99999999"));
    std::string config = R"~({"commercial": {"maxTotalSize": 100000000, "maxPackSize": 100000000,
        "common": {"maxDailySize": 100, "weeklyExtraSize": 100}}})~";
    ASSERT_TRUE(FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "storage_threshold.json", config));
    ThresholdGuard::GetInstance().ReInitConfig();

    std::string zipPath = TEST_DIR + "demo_pack.zip";
    ASSERT_TRUE(FileUtil::SaveStringToFile(zipPath, "zip content"));
    FaultLogPack::FaultLogPackData packData("DEMO_DOMAIN", "DEMO_EVENT");
    ThresholdGuard::GetInstance().CheckAfterPacking(packData, zipPath);
    ASSERT_EQ(packData.reason, 0);
    ASSERT_FALSE(packData.fileName.empty());
    ASSERT_FALSE(FileUtil::FileExists(zipPath));

    FaultLogPack::FaultLogPackData missData("DEMO_DOMAIN", "DEMO_EVENT");
    ThresholdGuard::GetInstance().CheckAfterPacking(missData, TEST_DIR + "not_exist.zip");
    ASSERT_EQ(missData.reason, FaultLogPack::RENAME_FILE_FAILED);

    FileUtil::RemoveFile(CLOUD_CFG_DIR + "hiview_config_version");
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "storage_threshold.json");
}
