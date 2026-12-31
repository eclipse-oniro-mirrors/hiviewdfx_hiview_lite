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
#include "sys_event_repeat_test.h"

#include <chrono>
#include <ctime>
#include <iostream>
#include <limits>
#include <memory>
#include <thread>

#include <gmock/gmock.h>
#include "event.h"
#include "hiview_global.h"
#include "sys_event.h"
#include "sys_event_dao.h"
#include "sys_event_repeat_db.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
constexpr char TEST_PATH[] = "/data/text/";
class TestContext : public HiviewContext {
public:
    std::string GetHiViewDirectory(HiviewContext::DirectoryType type)
    {
        return TEST_PATH;
    }
};
}
void SysEventRepeatTest::SetUpTestCase()
{
}

void SysEventRepeatTest::TearDownTestCase()
{
}

void SysEventRepeatTest::SetUp()
{
}

void SysEventRepeatTest::TearDown()
{
}

/**
 * @tc.name: CheckEventRepeatTest_01
 * @tc.desc: test the function of CheckEventRepeat with storage temporarily disabled.
 * @tc.type: FUNC
 */
HWTEST_F(SysEventRepeatTest, CheckEventRepeatTest_01, testing::ext::TestSize.Level0)
{
    TestContext context;
    HiviewGlobal::CreateInstance(context);
    SysEventCreator sysEventCreator("WINDOWMANAGER", "NO_FOCUS_WINDOW", SysEventCreator::FAULT);
    std::vector<int> values = {1, 2, 3};
    sysEventCreator.SetKeyValue("KEY", values);
    time_t now = time(nullptr);
    sysEventCreator.SetKeyValue("testTime", now);
    SysEvent sysEvent("test", nullptr, sysEventCreator);
    sysEvent.SetLevel("CRITICAL");
    int64_t testSeq = 0;
    sysEvent.SetEventSeq(testSeq);
    EventStore::SysEventDao::CheckRepeat(sysEvent);
    ASSERT_EQ(sysEvent.log_, LOG_ALLOW_PACK|LOG_PACKED);

    // the file-based store is temporarily disabled, so the repeat check is
    // degraded and a repeated event is still allowed to be packed
    SysEvent repeatSysEvent("test", nullptr, sysEventCreator);
    testSeq++;
    repeatSysEvent.SetLevel("CRITICAL");
    repeatSysEvent.SetEventSeq(testSeq);
    EventStore::SysEventDao::CheckRepeat(repeatSysEvent);
    ASSERT_EQ(repeatSysEvent.log_, LOG_ALLOW_PACK|LOG_PACKED);
}

/**
 * @tc.name: CheckEventRepeatTest_02
 * @tc.desc: test the function of CheckEventRepeat.
 * @tc.type: FUNC
 */

/**
 * @tc.name: CheckEventRepeatTest_03
 * @tc.desc: test the function of CheckEventRepeat.
 * @tc.type: FUNC
 */
HWTEST_F(SysEventRepeatTest, CheckEventRepeatTest_03, testing::ext::TestSize.Level0)
{
    TestContext context;
    HiviewGlobal::CreateInstance(context);
    SysEventCreator sysEventCreator("WINDOWMANAGER", "NO_FOCUS_WINDOW", SysEventCreator::STATISTIC);
    std::vector<int> values = {1, 2, 3};
    sysEventCreator.SetKeyValue("KEY", values);
    time_t now = time(nullptr);
    sysEventCreator.SetKeyValue("testTime", now);
    SysEvent sysEvent("test", nullptr, sysEventCreator);
    sysEvent.SetLevel("CRITICAL");
    int64_t testSeq = 0;
    sysEvent.SetEventSeq(testSeq);
    EventStore::SysEventDao::CheckRepeat(sysEvent);
    ASSERT_EQ(sysEvent.log_, 0);

    SysEvent repeatSysEvent("test", nullptr, sysEventCreator);
    testSeq++;
    repeatSysEvent.SetLevel("CRITICAL");
    repeatSysEvent.SetEventSeq(testSeq);
    EventStore::SysEventDao::CheckRepeat(repeatSysEvent);
    ASSERT_EQ(repeatSysEvent.log_, 0);
}

/**
 * @tc.name: RepeatDbApiTest001
 * @tc.desc: Test stub behavior of SysEventRepeatDb with storage temporarily disabled.
 * @tc.type: FUNC
 */
HWTEST_F(SysEventRepeatTest, RepeatDbApiTest001, testing::ext::TestSize.Level3)
{
    TestContext context;
    HiviewGlobal::CreateInstance(context);
    SysEventHashRecord record("DB_TEST_DOMAIN", "DB_TEST_NAME");
    record.eventHash = "dbhash1";
    record.happentime = 1000;
    // insert succeeds silently and no record is persisted
    ASSERT_TRUE(SysEventRepeatDb::GetInstance().Insert(record));
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(record), 0);

    // update behaves as if no record exists
    record.happentime = 2000;
    ASSERT_FALSE(SysEventRepeatDb::GetInstance().Update(record));

    // query non-exist record
    SysEventHashRecord missRec("DB_TEST_DOMAIN", "DB_TEST_NAME");
    missRec.eventHash = "not_exist_hash";
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(missRec), 0);

    // clear and release are no-ops, no crash
    SysEventRepeatDb::GetInstance().Clear(0);
    SysEventRepeatDb::GetInstance().Release();
    SUCCEED();
}

} // namespace HiviewDFX
} // namespace OHOS
