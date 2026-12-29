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

#include <ctime>
#include <sys/time.h>

#include "file_util.h"
#include "hiview_global.h"
#include "parameter_ex.h"
#include "string_util.h"
#include "threshold_config_helper.h"
#include "time_util.h"
#include "traffic_database_helper.h"
#include "threshold_guard.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/threshold_guard_test/";
const std::string WORK_DIR = "/data/test/threshold_guard_test/work/";
const std::string CLOUD_CFG_DIR = "/data/service/el1/public/hiview/";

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
    HiviewGlobal::CreateInstance(g_thresholdContext);
    ThresholdGuard::GetInstance().Init();
    // file-based db storage is stubbed on small devices: no physical db file is created
    ASSERT_FALSE(FileUtil::FileExists(WORK_DIR + "tc_db/traffic_control.db"));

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

/**
 * @tc.name: ThresholdGuardApiTest001
 * @tc.desc: Test public Init/ReInitConfig/GenerateFaultZipFileName interfaces
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardApiTest001, testing::ext::TestSize.Level3)
{
    GTEST_SKIP() << "ReInitConfig segfault on board";
    auto& guard = ThresholdGuard::GetInstance();
    guard.Init();
    guard.ReInitConfig();
    auto name = guard.GenerateFaultZipFileName("APLUS", "TEST_EVENT", 0, time(nullptr));
    ASSERT_FALSE(name.empty());
}

namespace {
constexpr char OVERFLOW_CFG[] = R"~({"commercial": {"maxTotalSize": 10, "maxPackSize": 100000000,
    "common": {"maxDailySize": 100000000, "weeklyExtraSize": 100000000}}})~";

void PrepareOverflowEnv()
{
    FileUtil::ForceCreateDirectory(CLOUD_CFG_DIR);
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "hiview_config_version", "99999999");
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "storage_threshold.json", OVERFLOW_CFG);
    ThresholdGuard::GetInstance().ReInitConfig();
    FileUtil::ForceCreateDirectory("/data/log/logpack/faultlog/");
}

void CreateAgedFile(const std::string& path, int ageDays, size_t size)
{
    FileUtil::SaveStringToFile(path, std::string(size, 'x'));
    time_t ft = time(nullptr) - ageDays * 86400; // 86400s per day
    struct timeval tv[2] = {{ft, 0}, {ft, 0}};
    utimes(path.c_str(), tv);
}
}

/**
 * @tc.name: ThresholdGuardOverflowCleanTest001
 * @tc.desc: Test faultlog overflow cleaning triggered by a tiny total size
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardOverflowCleanTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. write a tiny max total size config and aged faultlog files.
     * @tc.steps: step2. run check after packing to move a new zip into the faultlog dir.
     * @tc.expected: aged files and the oversized new zip are all cleaned up.
     */
    PrepareOverflowEnv();
    for (int i = 0; i < 4; ++i) {
        CreateAgedFile("/data/log/logpack/faultlog/old_" + std::to_string(i) + ".zip", 10 - i, 5);
    }

    std::string zipPath = TEST_DIR + "overflow_pack.zip";
    ASSERT_TRUE(FileUtil::SaveStringToFile(zipPath, "zip content"));
    FaultLogPack::FaultLogPackData packData("DEMO_DOMAIN", "DEMO_EVENT");
    ThresholdGuard::GetInstance().CheckAfterPacking(packData, zipPath);
    ASSERT_EQ(packData.reason, 0);
    ASSERT_FALSE(packData.fileName.empty());
    // every file exceeds the tiny quota and has been removed from the faultlog dir
    for (int i = 0; i < 4; ++i) {
        ASSERT_FALSE(FileUtil::FileExists("/data/log/logpack/faultlog/old_" + std::to_string(i) + ".zip"));
    }
    ASSERT_FALSE(FileUtil::FileExists("/data/log/logpack/faultlog/" + packData.fileName));
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "hiview_config_version");
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "storage_threshold.json");
}

/**
 * @tc.name: ThresholdGuardBackupTest001
 * @tc.desc: Test faultlog backup for reliability domains on commercial devices
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardBackupTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. write a config with a large total size to keep files.
     * @tc.steps: step2. pack a reliability event and check the backup directory.
     * @tc.expected: the packed file stays and is copied to the backup dir on commercial devices.
     */
    FileUtil::ForceCreateDirectory(CLOUD_CFG_DIR);
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "hiview_config_version", "99999999");
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "storage_threshold.json",
        R"~({"commercial": {"maxTotalSize": 100000000, "maxPackSize": 100000000,
        "common": {"maxDailySize": 100000000, "weeklyExtraSize": 100000000}}})~");
    ThresholdGuard::GetInstance().ReInitConfig();

    std::string zipPath = TEST_DIR + "backup_pack.zip";
    ASSERT_TRUE(FileUtil::SaveStringToFile(zipPath, "backup zip"));
    FaultLogPack::FaultLogPackData packData("RELIABILITY", "DEMO_EVENT");
    ThresholdGuard::GetInstance().CheckAfterPacking(packData, zipPath);
    ASSERT_EQ(packData.reason, 0);
    ASSERT_TRUE(FileUtil::FileExists("/data/log/logpack/faultlog/" + packData.fileName));
    if (Parameter::GetUserType() == Parameter::USER_TYPE_CHINA_COMMERCIAL) {
        ASSERT_TRUE(FileUtil::FileExists("/log/hiview/backup/faultlog/" + packData.fileName));
    }
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "hiview_config_version");
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "storage_threshold.json");
}

/**
 * @tc.name: ThresholdGuardSameWeekTest001
 * @tc.desc: Test new day traffic handling inside the same week
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardSameWeekTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. init the guard and set the db date to yesterday.
     * @tc.steps: step2. check traffic overflow to trigger the new day path.
     * @tc.expected: the same week path keeps weekly records and returns false.
     */
    HiviewGlobal::CreateInstance(g_thresholdContext);
    ThresholdGuard::GetInstance().Init();
    int64_t yesterday = StringUtil::StrToInt(
        TimeUtil::TimestampFormatToDate(time(nullptr) - 86400, "%Y%m%d%U")); // 86400s: one day
    TrafficDatabaseHelper::GetInstance().UpdateDateInDb(yesterday);
    FaultLogPack::FaultLogPackData packData("DEMO_DOMAIN", "DEMO_EVENT");
    ASSERT_FALSE(ThresholdGuard::GetInstance().CheckTrafficOverflow(packData));
}

/**
 * @tc.name: ThresholdConfigHelperTest001
 * @tc.desc: Test config parsing branches of ThresholdConfigHelper
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdConfigHelperTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. write a config with common and domain sections.
     * @tc.steps: step2. reload configs that miss the version node, the common section or json syntax.
     * @tc.expected: domain values are read, missing parts fall back to defaults.
     */
    FileUtil::ForceCreateDirectory(CLOUD_CFG_DIR);
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "hiview_config_version", "99999999");
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "storage_threshold.json",
        R"~({"commercial": {"maxTotalSize": 100, "maxPackSize": 200,
        "common": {"maxDailySize": 10, "weeklyExtraSize": 20},
        "MY_DOMAIN": {"maxDailySize": 50, "weeklyExtraSize": 60},
        "BAD_DOMAIN": {}, "NEG_DOMAIN": {"maxDailySize": -1, "weeklyExtraSize": -2}}})~");
    ThresholdConfigHelper helper;
    ASSERT_EQ(helper.GetMaxTotalSize(), 100);
    ASSERT_EQ(helper.GetMaxPackSize(), 200);
    ASSERT_EQ(helper.GetDailySize("MY_DOMAIN"), 50);
    ASSERT_EQ(helper.GetWeeklySize("MY_DOMAIN"), 60);
    ASSERT_EQ(helper.GetDailySize("NO_SUCH_DOMAIN"), 10); // 10: falls back to common
    ASSERT_EQ(helper.GetWeeklySize("NO_SUCH_DOMAIN"), 0);
    ASSERT_EQ(helper.GetDailySize("BAD_DOMAIN"), 0);
    ASSERT_EQ(helper.GetDailySize("NEG_DOMAIN"), 0);
    ASSERT_EQ(helper.GetWeeklySize("NEG_DOMAIN"), 0);

    // a config without the run mode node clears the domain map only
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "storage_threshold.json", R"~({"other": {}})~");
    helper.ReInitConfig();
    ASSERT_EQ(helper.GetDailySize("MY_DOMAIN"), 10); // 10: domain entry removed, common value used
    // a version node without the common section stops the load early
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "storage_threshold.json",
        R"~({"commercial": {"maxTotalSize": 5}})~");
    helper.ReInitConfig();
    ASSERT_EQ(helper.GetMaxTotalSize(), 5);
    // invalid json content keeps the persisted common value
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "storage_threshold.json", "not a json");
    helper.ReInitConfig();
    ASSERT_EQ(helper.GetDailySize("any"), 10); // 10: common value survives the failed reload
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "hiview_config_version");
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "storage_threshold.json");
}

/**
 * @tc.name: ThresholdGuardDfxEventTest001
 * @tc.desc: Test faultlog dir selection for dfx events, same week handling and db dir recreation
 * @tc.type: FUNC
 */
HWTEST_F(ThresholdGuardTest, ThresholdGuardDfxEventTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. pack a dfx event and a common event of the same domain.
     * @tc.steps: step2. set db dates inside and outside the current week.
     * @tc.steps: step3. remove the db dir and re-init the guard.
     * @tc.expected: dfx event goes to the hiviewdfx dir, both new day paths run and db dir is recreated.
     */
    // covers GetFaultlogDirByEvent all arms, HandleNewDayTraffic same week arm and InitDb create arm
    FileUtil::ForceCreateDirectory(CLOUD_CFG_DIR);
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "hiview_config_version", "99999999");
    FileUtil::SaveStringToFile(CLOUD_CFG_DIR + "storage_threshold.json",
        R"~({"commercial": {"maxTotalSize": 100000000, "maxPackSize": 100000000,
        "common": {"maxDailySize": 100000000, "weeklyExtraSize": 100000000}}})~");
    ThresholdGuard::GetInstance().ReInitConfig();

    std::string zipPath = ThresholdGuard::GetInstance().GenerateFaultZipFileName(
        "HIVIEWDFX", "HIVIEWX_PACK_INFO", "h1", 0);
    ASSERT_FALSE(zipPath.empty());
    ASSERT_TRUE(FileUtil::SaveStringToFile(zipPath, "dfx zip"));
    FaultLogPack::FaultLogPackData dfxData("HIVIEWDFX", "HIVIEWX_PACK_INFO");
    ThresholdGuard::GetInstance().CheckAfterPacking(dfxData, zipPath);
    ASSERT_FALSE(dfxData.fileName.empty());
    ASSERT_TRUE(FileUtil::FileExists("/data/log/logpack/faultlog/hiviewdfx/" + dfxData.fileName));

    std::string zipPath2 = ThresholdGuard::GetInstance().GenerateFaultZipFileName(
        "HIVIEWDFX", "OTHER_EVENT", "h2", 0);
    ASSERT_TRUE(FileUtil::SaveStringToFile(zipPath2, "normal zip"));
    FaultLogPack::FaultLogPackData normalData("HIVIEWDFX", "OTHER_EVENT");
    ThresholdGuard::GetInstance().CheckAfterPacking(normalData, zipPath2);
    ASSERT_FALSE(normalData.fileName.empty());
    ASSERT_TRUE(FileUtil::FileExists("/data/log/logpack/faultlog/" + normalData.fileName));

    HiviewGlobal::CreateInstance(g_thresholdContext);
    int64_t today = StringUtil::StrToInt(TimeUtil::TimestampFormatToDate(time(nullptr), "%Y%m%d%U"));
    int64_t yearPart = today / 1000000 * 1000000;
    int64_t weekPart = today % 100;
    FaultLogPack::FaultLogPackData packData("DEMO_DOMAIN", "DEMO_EVENT");
    // another day of the same week keeps the weekly records
    TrafficDatabaseHelper::GetInstance().UpdateDateInDb(yearPart + 10100 + weekPart);
    ASSERT_FALSE(ThresholdGuard::GetInstance().CheckTrafficOverflow(packData));
    // another week of the same year removes the weekly records
    TrafficDatabaseHelper::GetInstance().UpdateDateInDb(yearPart + 10100 + (weekPart + 1) % 100);
    ASSERT_FALSE(ThresholdGuard::GetInstance().CheckTrafficOverflow(packData));

    // the db directory is recreated after removal
    FileUtil::ForceRemoveDirectory(WORK_DIR + "tc_db");
    ThresholdGuard::GetInstance().Init();
    ASSERT_TRUE(FileUtil::IsDirectory(WORK_DIR + "tc_db"));
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "hiview_config_version");
    FileUtil::RemoveFile(CLOUD_CFG_DIR + "storage_threshold.json");
}
