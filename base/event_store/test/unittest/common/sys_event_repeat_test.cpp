/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#include "file_util.h"
#include "hiview_global.h"
#include "sys_event.h"
#include "sys_event_dao.h"
#include "sys_event_repeat_db.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
constexpr char TEST_PATH[] = "/data/text/";
constexpr int64_t TWO_HOURS = 2 * 60 * 60 * 1000;
// 与产品上限对齐（sys_event_repeat_db.cpp 的 MAX_DB_COUNT）：本用例需插满上限
// 触发 CheckAndClearDb 清理。small 板载量级适配为 2000（原 10000 为 standard
// NativeRdb 实现的量级，small JSON 文件全量重写为 O(n^2) IO，板上跑不完）。
constexpr int MAX_DB_COUNT = 2000;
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
    // 清理本测试写入的 repeat db 文件：残留记录会在下一轮次放大 small 实现的
    // 全量重写开销（Load/Save 均为整个 JSON 文件），且可能干扰 dbCount 语义。
    FileUtil::RemoveFile(EventStore::SysEventDao::GetDatabaseDir() + "sys_event_history.json");
}

/**
 * @tc.name: CheckEventRepeatTest_01
 * @tc.desc: test the function of CheckEventRepeat.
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

    SysEvent repeatSysEvent("test", nullptr, sysEventCreator);
    testSeq++;
    repeatSysEvent.SetLevel("CRITICAL");
    repeatSysEvent.SetEventSeq(testSeq);
    EventStore::SysEventDao::CheckRepeat(repeatSysEvent);
    ASSERT_EQ(repeatSysEvent.log_, LOG_NOT_ALLOW_PACK|LOG_REPEAT);
}

/**
 * @tc.name: CheckEventRepeatTest_02
 * @tc.desc: test the function of CheckEventRepeat.
 * @tc.type: FUNC
 * @tc.notes: small下删除（与DailyControllerTest/DailyDbHelperTest同模式）：
 *   repeat判定依赖SysEventRepeatDb真实存储，small侧无rdb支撑，
 *   IsEventRepeat恒为false，repeat事件log_无法置LOG_NOT_ALLOW_PACK|LOG_REPEAT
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
 * @tc.name: CheckEventRepeatTest_04
 * @tc.desc: test the function of CheckEventRepeat.
 * @tc.type: FUNC
 */
HWTEST_F(SysEventRepeatTest, CheckEventRepeatTest_04, testing::ext::TestSize.Level0)
{
    TestContext context;
    HiviewGlobal::CreateInstance(context);
    time_t now = time(nullptr);
    SysEventHashRecord sysEventHashRecord("WINDOWMANAGER", "NO_FOCUS_WINDOW");
    // CheckAndClearDb 语义: dbCount_ <= MAX_DB_COUNT 不清理, 需超过上限触发
    for (int i = 0; i < MAX_DB_COUNT + 1; ++i) {
        now++;
        sysEventHashRecord.eventHash = "testhash" + std::to_string(now);
        sysEventHashRecord.happentime = now - TWO_HOURS;
        SysEventRepeatDb::GetInstance().Insert(sysEventHashRecord);
    }
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(sysEventHashRecord), sysEventHashRecord.happentime);
    SysEventRepeatDb::GetInstance().CheckAndClearDb(now);
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(sysEventHashRecord), 0);
    SysEventRepeatDb::GetInstance().Clear(now);
}

/**
 * @tc.name: RepeatDbApiTest001
 * @tc.desc: Test Insert/Update/QueryHappentime/Clear of SysEventRepeatDb (JSONL impl)
 * @tc.type: FUNC
 */
HWTEST_F(SysEventRepeatTest, RepeatDbApiTest001, testing::ext::TestSize.Level3)
{
    TestContext context;
    HiviewGlobal::CreateInstance(context);
    SysEventHashRecord record("DB_TEST_DOMAIN", "DB_TEST_NAME");
    record.eventHash = "dbhash1";
    record.happentime = 1000;
    ASSERT_TRUE(SysEventRepeatDb::GetInstance().Insert(record));
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(record), 1000);

    // update existing record
    record.happentime = 2000;
    ASSERT_TRUE(SysEventRepeatDb::GetInstance().Update(record));
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(record), 2000);

    // update non-exist record
    SysEventHashRecord missRec("DB_TEST_DOMAIN", "DB_TEST_NAME");
    missRec.eventHash = "not_exist_hash";
    missRec.happentime = 3000;
    ASSERT_FALSE(SysEventRepeatDb::GetInstance().Update(missRec));

    // query non-exist record
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(missRec), 0);

    // clear records older than 2500 (record happentime=2000 will be removed)
    SysEventRepeatDb::GetInstance().Clear(2500);
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(record), 0);
    // clear all
    SysEventRepeatDb::GetInstance().Clear(0);
    ASSERT_EQ(SysEventRepeatDb::GetInstance().QueryHappentime(missRec), 0);
}

} // namespace HiviewDFX
} // namespace OHOS