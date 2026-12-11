/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include "event_export_write_test.h"

#include <memory>

#include "event_export_util.h"
#include "event_read_handler.h"
#include "event_write_handler.h"
#include "event_write_strategy_factory.h"
#include "export_event_packager.h"
#include "export_file_writer.h"
#include "export_json_file_builder.h"
#include "file_util.h"
#include "hiview_global.h"
#include "parameter.h"
#include "parameter_ex.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
const std::string MODULE_NAME = "TEST_MODULE";
const std::string EXPORT_DIR = "/data/test/";
const std::string TEST_DOMAIN = "TEST_DOMAIN";
const std::string TEST_EVENT_NAME = "TEST_NAME";
const EventVersion EVENT_VER {
    "SV0.0.1",
    "PV0.0.2",
};
constexpr int64_t MAX_FILE_SIZE = 2000000;
constexpr int32_t UID = 100;

std::string BuildEventStr()
{
    return R"~({"domain_":"TEST_DOMAIN", "name_":"TEST_NAME", "type_":4, "time_":1746415896989, "tz_":"+0000",
        "pid_":1, "tid_":1, "uid_":0, "log_":0, "id_":"17708195254699639651", "PARAM1":"teecd", "PARAM2":2317,
        "period_seq_":"", "level_":"CRITICAL", "seq_":76258})~";
}

std::shared_ptr<CachedEvent> BuildCacheEvent()
{
    std::string eventStr = BuildEventStr();
    return std::make_shared<CachedEvent>(EVENT_VER, TEST_DOMAIN, TEST_EVENT_NAME, eventStr, UID);
}

WriteStrategyParam BuildWriteStrategyParam()
{
    return WriteStrategyParam {
        MODULE_NAME,
        EXPORT_DIR,
        EVENT_VER,
        UID,
    };
}

void BuildCachedEventMap(CachedEventMap& cachedEventMap)
{
    cachedEventMap.emplace(TEST_DOMAIN, std::vector<std::pair<std::string, std::string>> {
        std::make_pair(TEST_EVENT_NAME, BuildEventStr()),
    });
}

void AssertWroteFiles(const std::string& srcFile, const std::string& destFile)
{
    ASSERT_NE(srcFile.find("U100"), std::string::npos);
    ASSERT_NE(destFile.find("U100"), std::string::npos);
    ASSERT_EQ(FileUtil::ExtractFileName(srcFile).size(), FileUtil::ExtractFileName(destFile).size());
}

std::string GenerateDevId()
{
    constexpr int32_t idLen = 65;
    char id[idLen] = {0};
    if (GetDevUdid(id, idLen) == 0) {
        return std::string(id);
    }
    return "";
}
}

void EventExportWriteTest::SetUpTestCase()
{
}

void EventExportWriteTest::TearDownTestCase()
{
}

void EventExportWriteTest::SetUp()
{
}

void EventExportWriteTest::TearDown()
{
}

/**
 * @tc.name: EventExportWriteTest001
 * @tc.desc: Test apis of ExportEventPackager
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportWriteTest, EventExportWriteTest001, testing::ext::TestSize.Level3)
{
    // covered chain functions: HandleRequest EventWriteHandler ExportDbStorage Replace QueryRange

    // covered chain functions: HandleRequest, InitReadRequest, EventWriteHandler

    ExportEventPackager packager(MODULE_NAME, EXPORT_DIR, EVENT_VER, UID, MAX_FILE_SIZE);
    std::string eventStr = BuildEventStr();
    ASSERT_TRUE(packager.AppendEvent(TEST_DOMAIN, TEST_EVENT_NAME, eventStr));
    packager.ClearPackagedFiles();
    ASSERT_TRUE(packager.AppendEvent(TEST_DOMAIN, TEST_EVENT_NAME, eventStr));
    ASSERT_TRUE(packager.Package());
    packager.HandlePackagedFiles();
    ASSERT_TRUE(packager.Package());
}

/**
 * @tc.name: EventExportWriteTest002
 * @tc.desc: Test apis of EventWriteStrategyFactory & WriteZipFileStrategy
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportWriteTest, EventExportWriteTest002, testing::ext::TestSize.Level3)
{
    auto strategy = EventWriteStrategyFactory::GetWriteStrategy(StrategyType::ZIP_JSON_FILE);
    ASSERT_NE(strategy, nullptr);
    ASSERT_EQ(strategy->GetPackagerKey(BuildCacheEvent()), "SV0.0.1_PV0.0.2_100");
    auto eventStr = BuildEventStr();
    ASSERT_FALSE(strategy->Write(eventStr, nullptr));

    auto strategyParam = BuildWriteStrategyParam();
    strategy->SetWriteStrategyParam(strategyParam);
    ASSERT_TRUE(strategy->Write(eventStr, [this] (const std::string& srcPath,
        const std::string& destPath) {
        AssertWroteFiles(srcPath, destPath);
    }));
}

/**
 * @tc.name: EventExportWriteTest003
 * @tc.desc: Test apis of ExportJsonFileBuilder
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportWriteTest, EventExportWriteTest003, testing::ext::TestSize.Level3)
{
    std::shared_ptr<ExportFileBaseBuilder> builder = std::make_shared<ExportJsonFileBuilder>(EVENT_VER);
    ASSERT_NE(builder, nullptr);
    CachedEventMap events;
    BuildCachedEventMap(events);
    std::string buildStr;
    ASSERT_TRUE(builder->Build(events, buildStr));
    ASSERT_GT(buildStr.size(), 0);
}


/**
 * @tc.name: EventExportWriteTest004
 * @tc.desc: Test apis of ExportFileWriter
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportWriteTest, EventExportWriteTest004, testing::ext::TestSize.Level3)
{
    ExportFileWriter fileWriter;
    fileWriter.SetExportFileWroteListener([this] (const std::string& srcPath,
        const std::string& destPath) {
        AssertWroteFiles(srcPath, destPath);
    });
    CachedEventMap events;
    BuildCachedEventMap(events);
    auto strategyParam = BuildWriteStrategyParam();
    ASSERT_FALSE(fileWriter.Write(nullptr, events, strategyParam));
    ASSERT_TRUE(fileWriter.Write(std::make_shared<ExportJsonFileBuilder>(EVENT_VER), events,
        strategyParam));
}

/**
 * @tc.name: EventExportWriteTest005
 * @tc.desc: Test apis of EventExportUtil
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportWriteTest, EventExportWriteTest005, testing::ext::TestSize.Level3)
{
    auto deviceId = EventExportUtil::GetDeviceId();
    if (Parameter::GetUserType() == Parameter::USER_TYPE_OVERSEA_COMMERCIAL) {
        ASSERT_EQ(deviceId, Parameter::GetString("persist.hiviewdfx.priv.packid", ""));
    } else {
        ASSERT_EQ(deviceId, GenerateDevId());
    }
}

namespace {
// 查询链依赖 HiviewGlobal 提供 db 目录(未初始化会空指针, 同 SysEventSequenceMgrTest)
class ExportTestContext : public HiviewContext {
public:
    std::string GetHiViewDirectory(DirectoryType type __UNUSED)
    {
        return "/data/test/EventExportChain";
    }
};
}

/**
 * @tc.name: EventWriteHandlerChainTest001
 * @tc.desc: Test EventWriteHandler full request chain with valid/invalid events
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportWriteTest, EventWriteHandlerChainTest001, testing::ext::TestSize.Level3)
{
    // covered chain functions: EventWriteHandler::HandleRequest, GetEventPackager, Finish, Rollback
    FileUtil::ForceCreateDirectory(EXPORT_DIR);
    // 1. null event: Rollback 分支返回失败
    {
        std::list<std::shared_ptr<CachedEvent>> events = { nullptr };
        std::string moduleName = MODULE_NAME;
        std::string exportDir = EXPORT_DIR;
        auto writeReq = std::make_shared<EventWriteRequest>(moduleName, events, exportDir, false, MAX_FILE_SIZE);
        EventWriteHandler writeHandler;
        ASSERT_FALSE(writeHandler.HandleRequest(writeReq));
    }
    // 2. 正常事件 + 未完成查询(isQueryCompleted=false): 早返回 true
    {
        std::list<std::shared_ptr<CachedEvent>> events = { BuildCacheEvent() };
        std::string moduleName = MODULE_NAME;
        std::string exportDir = EXPORT_DIR;
        auto writeReq = std::make_shared<EventWriteRequest>(moduleName, events, exportDir, false, MAX_FILE_SIZE);
        EventWriteHandler writeHandler;
        ASSERT_TRUE(writeHandler.HandleRequest(writeReq));
    }
    // 3. 正常事件 + 查询完成: Package 分支(同 version/uid 复用 packager 的 find 路径)
    {
        std::list<std::shared_ptr<CachedEvent>> events = { BuildCacheEvent(), BuildCacheEvent() };
        std::string moduleName = MODULE_NAME;
        std::string exportDir = EXPORT_DIR;
        auto writeReq = std::make_shared<EventWriteRequest>(moduleName, events, exportDir, true, MAX_FILE_SIZE);
        EventWriteHandler writeHandler;
        ASSERT_TRUE(writeHandler.HandleRequest(writeReq));
    }
}

/**
 * @tc.name: EventReadHandlerChainTest001
 * @tc.desc: Test EventReadHandler query chain with empty event list and empty db
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventExportWriteTest, EventReadHandlerChainTest001, testing::ext::TestSize.Level3)
{
    // covered chain functions: EventReadHandler::HandleRequest, QuerySysEventInRange,
    // QuerySysEvent, HandleQueryResult, SetEventExportedListener
    ExportTestContext ctx;
    HiviewGlobal::CreateInstance(ctx);
    FileUtil::ForceCreateDirectory(EXPORT_DIR);

    EventReadHandler readHandler;
    auto writeHandler = std::make_shared<EventWriteHandler>();
    readHandler.SetNextHandler(writeHandler);
    bool listenerCalled = false;
    readHandler.SetEventExportedListener([&listenerCalled] (int64_t begin, int64_t end) {
        listenerCalled = true;
    });

    // 1. 空 eventList: 查询循环不进, 直接回调完成 -> write 收到空事件列表
    {
        auto readReq = std::make_shared<EventReadRequest>();
        readReq->beginSeq = 0;
        readReq->endSeq = 10; // 10: test end seq
        readReq->moduleName = MODULE_NAME;
        readReq->maxSize = MAX_FILE_SIZE;
        readReq->exportDir = EXPORT_DIR;
        ASSERT_TRUE(readHandler.HandleRequest(readReq));
    }
    // 2. 大区间拆段(begin+1000<end 触发拆段) + 空 eventList
    {
        auto readReq = std::make_shared<EventReadRequest>();
        readReq->beginSeq = 0;
        readReq->endSeq = 2500; // 2500: 触发 QUERY_LIMIT 拆段
        readReq->moduleName = MODULE_NAME;
        readReq->maxSize = MAX_FILE_SIZE;
        readReq->exportDir = EXPORT_DIR;
        ASSERT_TRUE(readHandler.HandleRequest(readReq));
        ASSERT_TRUE(listenerCalled);
    }
    // 3. 非空 eventList + 空库: BuildQuery 查询空 db 走全链
    {
        auto readReq = std::make_shared<EventReadRequest>();
        readReq->beginSeq = 0;
        readReq->endSeq = 100; // 100: test range
        readReq->moduleName = MODULE_NAME;
        readReq->maxSize = MAX_FILE_SIZE;
        readReq->exportDir = EXPORT_DIR;
        readReq->eventList[TEST_DOMAIN] = { TEST_EVENT_NAME };
        ASSERT_TRUE(readHandler.HandleRequest(readReq));
    }
    HiviewGlobal::ReleaseInstance();
}
} // namespace HiviewDFX
} // namespace OHOS