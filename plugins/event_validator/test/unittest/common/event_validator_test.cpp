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
#include <iostream>
#include <unistd.h>

#include <gtest/gtest.h>

#include "daily_config.h"
#include "event_json_parser.h"
#include "event_validator.h"
#include "file_util.h"
#include "hiview_global.h"
#include "sys_event.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

class TestHiviewContext : public HiviewContext {
public:
    std::string GetHiViewDirectory(DirectoryType type) override
    {
        return "/data/test/hiview/event_validator";
    }
};

namespace {
const std::string TEST_DOMAIN = "HIVIEWDFX";
const std::string TEST_NAME = "PLUGIN_LOAD";
constexpr uint64_t HAPPEN_TIME_ONE_SECOND = 1000; // ms
constexpr uint64_t CREATE_TIME_ONE_SECOND = 1000 * 1000; // us
constexpr uint64_t CREATE_TIME_SIX_SECOND = 6 * 1000 * 1000; // us
TestHiviewContext g_context;

void InitPlugin(std::shared_ptr<EventValidator> plugin)
{
    TestHiviewContext context;
    plugin->SetHiviewContext(&context);
    plugin->OnLoad();
}

std::shared_ptr<SysEvent> CreateSysEvent(
    const std::string& domain = TEST_DOMAIN,
    const std::string& name = TEST_NAME,
    SysEventCreator::EventType type = SysEventCreator::BEHAVIOR)
{
    SysEventCreator sysEventCreator(domain, name, type);
    return std::make_shared<SysEvent>("", nullptr, sysEventCreator);
}
}

class EventValidatorTest : public testing::Test {
public:
    void SetUp()
    {
        HiviewGlobal::CreateInstance(g_context);
        EventJsonParser::GetInstance()->ReadDefFile();
    }

    void TearDown()
    {
        HiviewGlobal::ReleaseInstance();
    }
};

/**
 * @tc.name: EventValidatorTest001
 * @tc.desc: invalid OnLoad test.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest001, TestSize.Level1)
{
    // covered chain functions: IsValidSysEvent, CheckEvent, DecorateSysEvent, HashEvent

    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    plugin->OnLoad();
    ASSERT_TRUE(plugin->GetHiviewContext() == nullptr);
    plugin->OnUnload();
}

/**
 * @tc.name: EventValidatorTest002
 * @tc.desc: valid OnLoad test.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest002, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    ASSERT_TRUE(plugin->GetHiviewContext() != nullptr);
    plugin->OnUnload();
}

/**
 * @tc.name: EventValidatorTest003
 * @tc.desc: OnEvent test, null event.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest003, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    std::shared_ptr<Event> event = nullptr;
    ASSERT_FALSE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest004
 * @tc.desc: OnEvent test, non-sys event.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest004, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    std::shared_ptr<Event> event = std::make_shared<Event>("");
    ASSERT_FALSE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest005
 * @tc.desc: OnEvent test, non-sys event.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest005, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    std::shared_ptr<Event> event = std::make_shared<Event>("");
    event->messageType_ = Event::MessageType::SYS_EVENT;
    ASSERT_FALSE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest006
 * @tc.desc: OnEvent test, normal event.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest006, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    std::shared_ptr<Event> event = CreateSysEvent();
    ASSERT_TRUE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest007
 * @tc.desc: OnEvent test, delayed event, for time jump scene.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest007, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);

    std::shared_ptr<Event> event = CreateSysEvent();
    event->happenTime_ = 1000; // 1000ms
    event->createTime_ = 0; // for time jump scene
    ASSERT_TRUE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest008
 * @tc.desc: OnEvent test, delayed event, delayed 5s.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest008, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);

    // first event, delayed 5s
    std::shared_ptr<Event> event1 = CreateSysEvent();
    event1->happenTime_ = HAPPEN_TIME_ONE_SECOND;
    event1->createTime_ = CREATE_TIME_SIX_SECOND;
    ASSERT_TRUE(plugin->OnEvent(event1));

    // second event, delayed 5s
    ASSERT_TRUE(plugin->OnEvent(event1));

    // third event, not delayed
    usleep(10000); // 10000: sleep for 10ms to prevent repetition
    std::shared_ptr<Event> event2 = CreateSysEvent();
    event2->happenTime_ = HAPPEN_TIME_ONE_SECOND;
    event2->createTime_ = CREATE_TIME_ONE_SECOND;
    ASSERT_TRUE(plugin->OnEvent(event2));

    // fourth event, not delayed
    ASSERT_TRUE(plugin->OnEvent(event2));
}

/**
 * @tc.name: EventValidatorTest009
 * @tc.desc: OnEvent test, invalid domain.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest009, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    std::shared_ptr<Event> event = CreateSysEvent("");
    ASSERT_FALSE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest010
 * @tc.desc: OnEvent test, invalid name.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest010, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    std::shared_ptr<Event> event = CreateSysEvent(TEST_DOMAIN, "");
    ASSERT_FALSE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest011
 * @tc.desc: OnEvent test, non-existent event.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest011, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    std::shared_ptr<Event> event = CreateSysEvent("N_EXIST_DOMAIN", "N_EXIST_NAME");
    ASSERT_FALSE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest012
 * @tc.desc: OnEvent test, invalid type.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest012, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    std::shared_ptr<Event> event = CreateSysEvent(TEST_DOMAIN, TEST_NAME, SysEventCreator::FAULT);
    ASSERT_FALSE(plugin->OnEvent(event));
}

/**
 * @tc.name: EventValidatorTest013
 * @tc.desc: OnEvent test, duplicate event.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest013, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);

    // create same events
    SysEventCreator sysEventCreator(TEST_DOMAIN, TEST_NAME, SysEventCreator::BEHAVIOR);
    std::shared_ptr<Event> event1 = std::make_shared<SysEvent>("", nullptr, sysEventCreator);
    ASSERT_TRUE(plugin->OnEvent(event1));
    std::shared_ptr<Event> event2 = std::make_shared<SysEvent>("", nullptr, sysEventCreator);
    ASSERT_FALSE(plugin->OnEvent(event2));
}

/**
 * @tc.name: EventValidatorTest014
 * @tc.desc: OnConfigUpdate test.
 * @tc.type: FUNC
 * @tc.require: issueICAH56
 */
HWTEST_F(EventValidatorTest, EventValidatorTest014, TestSize.Level1)
{
    std::shared_ptr<EventValidator> plugin = std::make_shared<EventValidator>();
    InitPlugin(plugin);
    plugin->OnConfigUpdate("", "");
    std::shared_ptr<Event> event = CreateSysEvent();
    ASSERT_TRUE(plugin->OnEvent(event));
}

namespace {
constexpr char DAILY_CFG_DIR[] = "/data/test/daily_cfg/";
// 合法配置：Beta/Commercial 双版本节点（板上 GetVersionTypeStr 二选一命中）
// Common 四类阈值 + Custom 两域三事件
constexpr char VALID_DAILY_CFG[] = R"~({
    "Beta": {
        "Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9},
        "Custom": {
            "D1": {"E1": 11},
            "D2": {"E2": 13, "E3": 17}
        }
    },
    "Commercial": {
        "Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9},
        "Custom": {
            "D1": {"E1": 11},
            "D2": {"E2": 13, "E3": 17}
        }
    }
})~";

std::string WriteDailyCfg(const std::string& name, const std::string& content)
{
    FileUtil::ForceCreateDirectory(DAILY_CFG_DIR);
    std::string path = std::string(DAILY_CFG_DIR) + name;
    if (!FileUtil::SaveStringToFile(path, content)) {
        return "";
    }
    return path;
}
}

/**
 * @tc.name: DailyConfigTest001
 * @tc.desc: DailyConfig with non-existent config file
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest001, TestSize.Level3)
{
    // covered chain functions: DailyConfig::Parse (root == nullptr)
    DailyConfig config("/data/test/daily_cfg/non_existent.json");
    ASSERT_FALSE(config.IsValid());
}

/**
 * @tc.name: DailyConfigTest002
 * @tc.desc: DailyConfig with valid config file and GetThreshold lookup chain
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest002, TestSize.Level3)
{
    // covered chain functions: Parse, ParseCommonThreshold, ParseCustomThreshold,
    // ParseThresholdOfDomain, ParseThresholdOfName, GetThreshold
    auto path = WriteDailyCfg("valid.json", VALID_DAILY_CFG);
    ASSERT_FALSE(path.empty());
    DailyConfig config(path);
    ASSERT_TRUE(config.IsValid());
    // custom threshold hit
    ASSERT_EQ(config.GetThreshold("D1", "E1", 1), 11); // 1: FAULT type
    ASSERT_EQ(config.GetThreshold("D2", "E3", 4), 17); // 4: BEHAVIOR type
    // common threshold fallback
    ASSERT_EQ(config.GetThreshold("NO_DOMAIN", "NO_EVENT", 1), 3); // 1: FAULT type
    ASSERT_EQ(config.GetThreshold("NO_DOMAIN", "NO_EVENT", 2), 5); // 2: STATISTIC type
    // no hit, return 0
    ASSERT_EQ(config.GetThreshold("NO_DOMAIN", "NO_EVENT", 99), 0); // 99: invalid type
}

/**
 * @tc.name: DailyConfigTest003
 * @tc.desc: DailyConfig with missing version node
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest003, TestSize.Level3)
{
    // covered chain functions: DailyConfig::Parse (version node == nullptr)
    auto path = WriteDailyCfg("no_version.json", R"~({"NotExistVersion": {"Common": {}}})~");
    ASSERT_FALSE(path.empty());
    DailyConfig config(path);
    ASSERT_FALSE(config.IsValid());
}

/**
 * @tc.name: DailyConfigTest004
 * @tc.desc: DailyConfig with missing Common node
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest004, TestSize.Level3)
{
    // covered chain functions: ParseCommonThreshold (comConfig == nullptr)
    auto path = WriteDailyCfg("no_common.json", R"~({
        "Beta": {"Custom": {"D1": {"E1": 11}}},
        "Commercial": {"Custom": {"D1": {"E1": 11}}}
    })~");
    ASSERT_FALSE(path.empty());
    DailyConfig config(path);
    ASSERT_FALSE(config.IsValid());
}

/**
 * @tc.name: DailyConfigTest005
 * @tc.desc: DailyConfig with missing key in Common node
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest005, TestSize.Level3)
{
    // covered chain functions: ParseCommonThreshold (configValue < 0, key missing)
    auto path = WriteDailyCfg("common_missing_key.json", R"~({
        "Beta": {"Common": {"FAULT": 3}, "Custom": {"D1": {"E1": 11}}},
        "Commercial": {"Common": {"FAULT": 3}, "Custom": {"D1": {"E1": 11}}}
    })~");
    ASSERT_FALSE(path.empty());
    DailyConfig config(path);
    ASSERT_FALSE(config.IsValid());
}

/**
 * @tc.name: DailyConfigTest006
 * @tc.desc: DailyConfig with negative value in Common node
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest006, TestSize.Level3)
{
    // covered chain functions: ParseCommonThreshold (configValue < 0, explicit negative)
    auto path = WriteDailyCfg("common_negative.json", R"~({
        "Beta": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": -1, "BEHAVIOR": 9},
                 "Custom": {"D1": {"E1": 11}}},
        "Commercial": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": -1, "BEHAVIOR": 9},
                 "Custom": {"D1": {"E1": 11}}}
    })~");
    ASSERT_FALSE(path.empty());
    DailyConfig config(path);
    ASSERT_FALSE(config.IsValid());
}

/**
 * @tc.name: DailyConfigTest007
 * @tc.desc: DailyConfig with missing Custom node
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest007, TestSize.Level3)
{
    // covered chain functions: ParseCustomThreshold (customConfig == nullptr)
    auto path = WriteDailyCfg("no_custom.json", R"~({
        "Beta": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9}},
        "Commercial": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9}}
    })~");
    ASSERT_FALSE(path.empty());
    DailyConfig config(path);
    ASSERT_FALSE(config.IsValid());
}

/**
 * @tc.name: DailyConfigTest008
 * @tc.desc: DailyConfig with non-object Custom entry and empty Custom node
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest008, TestSize.Level3)
{
    // covered chain functions: ParseThresholdOfDomain (cJSON_IsObject false),
    // ParseCustomThreshold (empty custom, loop not entered)
    auto path = WriteDailyCfg("custom_not_object.json", R"~({
        "Beta": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9},
                 "Custom": {"D1": 5}},
        "Commercial": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9},
                 "Custom": {"D1": 5}}
    })~");
    ASSERT_FALSE(path.empty());
    DailyConfig invalidConfig(path);
    ASSERT_FALSE(invalidConfig.IsValid());

    auto emptyPath = WriteDailyCfg("custom_empty.json", R"~({
        "Beta": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9}, "Custom": {}},
        "Commercial": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9}, "Custom": {}}
    })~");
    ASSERT_FALSE(emptyPath.empty());
    DailyConfig emptyCustom(emptyPath);
    ASSERT_TRUE(emptyCustom.IsValid());
    ASSERT_EQ(emptyCustom.GetThreshold("D1", "E1", 1), 3); // 1: FAULT type, common fallback
}

/**
 * @tc.name: DailyConfigTest009
 * @tc.desc: DailyConfig with negative value in Custom node
 * @tc.type: FUNC
 * @tc.require: issueIC607P
 */
HWTEST_F(EventValidatorTest, DailyConfigTest009, TestSize.Level3)
{
    // covered chain functions: ParseThresholdOfName (value < 0)
    auto path = WriteDailyCfg("custom_negative.json", R"~({
        "Beta": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9},
                 "Custom": {"D1": {"E1": -3}}},
        "Commercial": {"Common": {"FAULT": 3, "STATISTIC": 5, "SECURITY": 7, "BEHAVIOR": 9},
                 "Custom": {"D1": {"E1": -3}}}
    })~");
    ASSERT_FALSE(path.empty());
    DailyConfig config(path);
    ASSERT_FALSE(config.IsValid());
}
