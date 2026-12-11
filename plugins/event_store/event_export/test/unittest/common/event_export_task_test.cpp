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

#include "event_export_task.h"
#include "export_db_manager.h"
#include "export_db_storage.h"
#include "file_util.h"
#include "hiview_global.h"

using namespace testing::ext;

namespace OHOS {
namespace HiviewDFX {
namespace {
constexpr char TEST_WORK_DIR[] = "/data/test/test_data/export_task_work/";
constexpr char TEST_EXPORT_DIR[] = "/data/test/test_data/export_task_out/";
constexpr char TEST_EVENTS_CFG[] = "/data/test/test_data/export_task_cfg/events.json";
constexpr char TEST_EVENTS_CFG_NOT_EXIST[] = "/data/test/test_data/export_task_cfg/not_exist.json";
constexpr int64_t EXPORT_MAX_CNT = 1000000; // same as event_export_task.cpp
constexpr int64_t PRE_SEED_SEQ = 100;

class ExportTaskTestContext : public HiviewContext {
public:
    std::string GetHiViewDirectory(DirectoryType type)
    {
        return TEST_WORK_DIR;
    }
};
// 必须静态: SetUp 局部 context 在 SetUp 返回后销毁, HiviewGlobal 持悬垂指针,
// 后续 ExportDbManager 构造链的 GetHiViewDirectory 虚调用会段错
ExportTaskTestContext g_exportTaskContext;

// 可控子类：覆盖 ParseExportEventList/GetExportRangeEndSeq 定向触发各分支
class TestExportTask : public EventExportTask {
public:
    explicit TestExportTask(std::shared_ptr<ExportConfig> config) : EventExportTask(config) {}

    // protected -> public 转发，直测内部分支
    bool CallParseExportEventList(ExportEventList& list)
    {
        return ParseExportEventList(list);
    }

    // 显式父类直调(非虚): 008 直测父类 ParseExportEventList 的
    // eventsConfigFiles 解析链, 绕过子类 override 的自填充逻辑
    bool CallParentParseExportEventList(ExportEventList& list)
    {
        return EventExportTask::ParseExportEventList(list);
    }

    void CallOnTaskRun()
    {
        OnTaskRun();
    }

    void SetRangeEndSeq(int64_t seq)
    {
        endSeq_ = seq;
    }

    void SetParseResult(bool parseRet, bool fillList)
    {
        parseRet_ = parseRet;
        fillList_ = fillList;
    }

protected:
    bool ParseExportEventList(ExportEventList& list) override
    {
        if (config_ == nullptr) {
            // null config 走父类分支(返回 false), 供 001 直测
            return EventExportTask::ParseExportEventList(list);
        }
        if (fillList_) {
            list["TEST_EXPORT_DOMAIN"] = {"TEST_EXPORT_EVENT"};
        }
        return parseRet_;
    }

    int64_t GetExportRangeEndSeq() override
    {
        return endSeq_;
    }

private:
    int64_t endSeq_ = 0;
    bool parseRet_ = true;
    bool fillList_ = true;
};

std::shared_ptr<ExportConfig> BuildConfig(const std::string& moduleName, const std::string& enabledVal,
    int64_t maxCapcity)
{
    auto config = std::make_shared<ExportConfig>();
    config->moduleName = moduleName;
    // 未设置的参数 GetStringValue 返回 ""：enabledVal 取 "" 即开关为开
    config->exportSwitchParam.name = "persist.hiviewdfx.test.export_switch";
    config->exportSwitchParam.enabledVal = enabledVal;
    config->exportDir = TEST_EXPORT_DIR;
    config->maxCapcity = maxCapcity;
    config->maxSize = 2000000; // 2000000: test max size
    config->taskType = 180; // 180: test task type
    return config;
}
}

class EventExportTaskTest : public testing::Test {
public:
    void SetUp()
    {
        FileUtil::ForceCreateDirectory(TEST_WORK_DIR);
        FileUtil::ForceCreateDirectory(TEST_EXPORT_DIR);
        HiviewGlobal::CreateInstance(g_exportTaskContext);
    }

    void TearDown()
    {
        HiviewGlobal::ReleaseInstance();
    }
};

/**
 * @tc.name: EventExportTaskTest001
 * @tc.desc: EventExportTask with null config
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportTaskTest, EventExportTaskTest001, TestSize.Level3)
{
    // covered chain functions: ExportBaseTask::Run (config null),
    // EventExportTask::OnTaskRun (config null), ParseExportEventList (config null)
    TestExportTask task(nullptr);
    task.Run();
    task.CallOnTaskRun();
    ExportEventList list;
    ASSERT_FALSE(task.CallParseExportEventList(list));
}

/**
 * @tc.name: EventExportTaskTest002
 * @tc.desc: OnTaskRun with export switch off
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportTaskTest, EventExportTaskTest002, TestSize.Level3)
{
    // covered chain functions: OnTaskRun (switch off -> early return),
    // EventExportUtil::SyncDbByExportSwitchStatus (off branch, no record written)
    auto config = BuildConfig("mod_off", "true", 1000); // 1000: not full
    TestExportTask task(config);
    task.SetRangeEndSeq(500); // 500: test end seq
    task.CallOnTaskRun();
    // switch off: no enable record written into db
    ASSERT_EQ(ExportDbManager::GetInstance().GetExportBeginSeq("mod_off"), INVALID_SEQ_VAL);
}

/**
 * @tc.name: EventExportTaskTest003
 * @tc.desc: OnTaskRun with unwritable db dir, begin seq is invalid
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportTaskTest, EventExportTaskTest003, TestSize.Level3)
{
    // covered chain functions: OnTaskRun (switch on), SyncDbByExportSwitchStatus (on branch,
    // write failed silently), InitReadRequest (beginSeq invalid -> return false)
    // 前置：sys_event_export db 目录尚不存在，db 写入静默失败 -> begin seq 为 INVALID
    auto config = BuildConfig("mod_inv", "", 1000); // 1000: not full
    TestExportTask task(config);
    task.SetRangeEndSeq(500); // 500: test end seq
    task.SetParseResult(true, true);
    task.CallOnTaskRun();
    ASSERT_EQ(ExportDbManager::GetInstance().GetExportEndSeq("mod_inv"), INVALID_SEQ_VAL);

    // 建立 db 目录，后续用例的 db 可写
    FileUtil::ForceCreateDirectory(std::string(TEST_WORK_DIR) + "sys_event_export/");
}

/**
 * @tc.name: EventExportTaskTest004
 * @tc.desc: OnTaskRun with full export directory
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportTaskTest, EventExportTaskTest004, TestSize.Level3)
{
    // covered chain functions: OnTaskRun (dir full -> early return),
    // SyncDbByExportSwitchStatus (on branch, record exists -> no write)
    // 预置 enable 记录：sync 走 on 分支但不重复写
    ExportDbManager::GetInstance().HandleExportSwitchChanged("mod_full", PRE_SEED_SEQ);
    // maxCapcity 0：目录占用恒大于等于 0 -> 视为已满
    auto config = BuildConfig("mod_full", "", 0);
    TestExportTask task(config);
    task.SetRangeEndSeq(500); // 500: test end seq
    task.CallOnTaskRun();
    // switch on + dir full：db 记录保持，无导出任务执行
    ASSERT_EQ(ExportDbManager::GetInstance().GetExportBeginSeq("mod_full"), PRE_SEED_SEQ);
    ASSERT_EQ(ExportDbManager::GetInstance().GetExportEndSeq("mod_full"), INVALID_SEQ_VAL);
}

/**
 * @tc.name: EventExportTaskTest005
 * @tc.desc: InitReadRequest with end seq less than begin seq
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportTaskTest, EventExportTaskTest005, TestSize.Level3)
{
    // covered chain functions: InitReadRequest (maxSeq < beginSeq -> return false)
    ExportDbManager::GetInstance().HandleExportSwitchChanged("mod_seq", PRE_SEED_SEQ);
    auto config = BuildConfig("mod_seq", "", 1000); // 1000: not full
    TestExportTask task(config);
    task.SetRangeEndSeq(PRE_SEED_SEQ - 1); // less than begin seq
    task.SetParseResult(true, true);
    task.CallOnTaskRun();
    // invalid range: export task not finished
    ASSERT_EQ(ExportDbManager::GetInstance().GetExportEndSeq("mod_seq"), INVALID_SEQ_VAL);
}

/**
 * @tc.name: EventExportTaskTest006
 * @tc.desc: Run whole export task, range exceeds limit, end seq is clamped
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportTaskTest, EventExportTaskTest006, TestSize.Level3)
{
    // covered chain functions: ExportBaseTask::Run (create export dir),
    // OnTaskRun (full chain), InitReadRequest (endSeq exceed limit -> clamp),
    // ParseExportEventList (overridden fill), handler chain + exported listener
    ExportDbManager::GetInstance().HandleExportSwitchChanged("mod_over", PRE_SEED_SEQ);
    auto config = BuildConfig("mod_over", "", 1000); // 1000: not full
    TestExportTask task(config);
    // 超出单次导出上限（begin + EXPORT_MAX_CNT）
    task.SetRangeEndSeq(PRE_SEED_SEQ + 2 * EXPORT_MAX_CNT);
    task.SetParseResult(true, true);
    task.Run();
    // 导出链完成后 end seq 被回写为 begin + EXPORT_MAX_CNT
    ASSERT_EQ(ExportDbManager::GetInstance().GetExportEndSeq("mod_over"),
        PRE_SEED_SEQ + EXPORT_MAX_CNT);
}

/**
 * @tc.name: EventExportTaskTest007
 * @tc.desc: InitReadRequest with empty export event list
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportTaskTest, EventExportTaskTest007, TestSize.Level3)
{
    // covered chain functions: InitReadRequest (endSeq not exceed -> endSeq = maxSeq,
    // event list parse failed -> return false)
    ExportDbManager::GetInstance().HandleExportSwitchChanged("mod_parse", PRE_SEED_SEQ);
    auto config = BuildConfig("mod_parse", "", 1000); // 1000: not full
    TestExportTask task(config);
    task.SetRangeEndSeq(500); // 500: not exceed limit -> endSeq = maxSeq
    task.SetParseResult(false, false); // parse failed
    task.CallOnTaskRun();
    // event list invalid: export task not started
    ASSERT_EQ(ExportDbManager::GetInstance().GetExportEndSeq("mod_parse"), INVALID_SEQ_VAL);
}

/**
 * @tc.name: EventExportTaskTest008
 * @tc.desc: ParseExportEventList with different events config files
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportTaskTest, EventExportTaskTest008, TestSize.Level3)
{
    // covered chain functions: ParseExportEventList (eventsConfigFiles empty ->
    // GetAllCollectEvents), ParseExportEventList (max_element + GetParser emplace/find),
    // ExportEventListParser::GetExportEventList
    // 1. events config files not configured: use default collect events
    {
        auto config = BuildConfig("mod_list", "", 1000); // 1000: not full
        config->eventsConfigFiles = {};
        TestExportTask task(config);
        ExportEventList list;
        // 父类直调: 走 eventsConfigFiles.empty() -> GetAllCollectEvents 分支
        ASSERT_TRUE(task.CallParentParseExportEventList(list));
    }
    // 2. one existing config file (higher version) + one not exist (version 0)
    {
        FileUtil::ForceCreateDirectory("/data/test/test_data/export_task_cfg/");
        std::string content = R"~({
            "configurationInfo": {"configurationVersion": 5},
            "events": [{"domain": "TEST_EXPORT_DOMAIN", "names": ["TEST_EXPORT_EVENT_A", "TEST_EXPORT_EVENT_B"]}]
        })~";
        ASSERT_TRUE(FileUtil::SaveStringToFile(TEST_EVENTS_CFG, content));
        auto config = BuildConfig("mod_list2", "", 1000); // 1000: not full
        config->eventsConfigFiles = {TEST_EVENTS_CFG, TEST_EVENTS_CFG_NOT_EXIST};
        TestExportTask task(config);
        ExportEventList list;
        // 父类直调: max_element 选高版本文件 -> GetParser emplace/find -> GetExportEventList
        ASSERT_TRUE(task.CallParentParseExportEventList(list));
        ASSERT_NE(list.find("TEST_EXPORT_DOMAIN"), list.end());
        ASSERT_EQ(list["TEST_EXPORT_DOMAIN"].size(), 2); // 2: two configured event names
    }
}
} // namespace HiviewDFX
} // namespace OHOS
