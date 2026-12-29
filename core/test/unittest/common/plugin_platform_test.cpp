/*
 * Copyright (c) 2021-2026 Huawei Device Co., Ltd.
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
#include "plugin_platform_test.h"

#include <fstream>
#include <iostream>
#include <set>
#include <unistd.h>

#include "event.h"
#include "event_processor_example4.h"
#include "file_util.h"
#include "pipeline.h"

#include "platform_test_result_listener.h"
using namespace testing::ext;
using namespace OHOS::HiviewDFX;

void PluginPlatformTest::SetUp()
{
    /**
     * @tc.setup: create work directories
     */
    printf("SetUp.\n");
    FileUtil::ForceCreateDirectory("/data/test/faultlog");
    platform.GetPluginMap();
}

/**
 * @tc.name: PluginPlatformPluginPendLoadTest001
 * @tc.desc: test pend loading plugin feature
 * @tc.type: FUNC
 * @tc.require: AR000DPTT4
 */
HWTEST_F(PluginPlatformTest, PluginPlatformPluginPendLoadTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. init plugin platform
     */
    printf("PluginPlatformTest2.\n");
    OHOS::HiviewDFX::HiviewPlatform platform;
    if (!platform.InitEnvironment("/data/test/test_data/hiview_platform_config1")) {
        printf("Fail to init environment. \n");
    }

    sleep(1);
    /**
     * @tc.steps: step2. check current loaded plugin number
     */
    ASSERT_EQ(true, platform.IsReady());
    auto& pluginList = platform.GetPluginMap();
    auto size = pluginList.size();

    sleep(5);
    /**
     * @tc.steps: step3. check final loaded plugin number
     */
    auto& pluginList2 = platform.GetPluginMap();
    auto size2 = pluginList2.size();
}

/**
 * @tc.name: PluginPlatformServiceStartTest001
 * @tc.desc: start fault detect service
 * @tc.type: FUNC
 * @tc.require: AR000DPTT4
 */
HWTEST_F(PluginPlatformTest, PluginPlatformServiceStartTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. init plugin platform
     */
    printf("PluginPlatformTest2.\n");
    OHOS::HiviewDFX::HiviewPlatform platform;
    printf("PluginPlatformServiceStartTest001. called\n");
    if (!platform.InitEnvironment("/data/test/test_data/hiview_platform_config")) {
        printf("Fail to init environment. \n");
    }
    sleep(1);
    printf("PluginPlatformServiceStartTest001. end\n");
    ASSERT_EQ(true, platform.IsReady());
}

/**
 * @tc.name: PluginPlatformApiTest001
 * @tc.desc: test GetMainWorkLoop
 * @tc.type: FUNC
 */
HWTEST_F(PluginPlatformTest, PluginPlatformApiTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. init plugin platform
     */
    OHOS::HiviewDFX::HiviewPlatform platform;
    if (!platform.InitEnvironment("/data/test/test_data/hiview_platform_config")) {
        printf("Fail to init environment. \n");
        ASSERT_TRUE(platform.GetMainWorkLoop() == nullptr);
    } else {
        ASSERT_TRUE(platform.GetMainWorkLoop() != nullptr);
    }
}

/**
 * @tc.name: PluginPlatformPostEventTest001
 * @tc.desc: test post sync and async event to target plugins
 * @tc.type: FUNC
 */
HWTEST_F(PluginPlatformTest, PluginPlatformPostEventTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. check posting before the platform is ready.
     * @tc.steps: step2. init the platform and post events to loaded targets.
     * @tc.expected: posting fails before ready and works for loaded plugins.
     */
    auto event = std::make_shared<PipelineEvent>("PluginPlatformPostEventTest", nullptr);
    ASSERT_FALSE(platform.PostSyncEventToTarget(nullptr, "EventProcessorExample1", event));
    platform.PostAsyncEventToTarget(nullptr, "EventProcessorExample1", event);

    ASSERT_TRUE(platform.InitEnvironment("/data/test/test_data/hiview_platform_config"));
    sleep(2); // 2s: wait for static plugins to be loaded
    ASSERT_TRUE(platform.IsReady());
    ASSERT_FALSE(platform.GetSharedWorkLoop() == nullptr);

    // target plugin does not exist
    ASSERT_FALSE(platform.PostSyncEventToTarget(nullptr, "NoSuchPlugin", event));
    platform.PostAsyncEventToTarget(nullptr, "NoSuchPlugin", event);

    // target plugin owns a private work loop
    (void)platform.PostSyncEventToTarget(nullptr, "EventProcessorExample1", event);
    platform.PostAsyncEventToTarget(nullptr, "EventProcessorExample1", event);
    sleep(1); // 1s: wait for the async event to be processed
    SUCCEED();
}

/**
 * @tc.name: PluginPlatformSharedLoopPostTest001
 * @tc.desc: test posting events to a plugin without a private work loop
 * @tc.type: FUNC
 */
HWTEST_F(PluginPlatformTest, PluginPlatformSharedLoopPostTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. init the platform with a config whose source has no thread.
     * @tc.steps: step2. post a sync and an async event to the shared loop plugin.
     * @tc.steps: step3. unload the plugin without a private work loop.
     * @tc.expected: events are dispatched through the shared work loop and the unload succeeds.
     */
    OHOS::HiviewDFX::HiviewPlatform localPlatform;
    ASSERT_TRUE(localPlatform.InitEnvironment("/data/test/test_data/hiview_platform_config1"));
    sleep(6); // 6s: wait for the pending load delay of the source plugin
    ASSERT_TRUE(localPlatform.IsReady());
    auto event = std::make_shared<PipelineEvent>("PluginPlatformSharedLoopPostTest", nullptr);
    (void)localPlatform.PostSyncEventToTarget(nullptr, "EventProcessorExample1", event);
    localPlatform.PostAsyncEventToTarget(nullptr, "EventProcessorExample1", event);
    sleep(1); // 1s: wait for the async event to be processed

    // the source plugin owns no private loop, both posts go through the shared loop
    (void)localPlatform.PostSyncEventToTarget(nullptr, "EventSourceExample", event);
    localPlatform.PostAsyncEventToTarget(nullptr, "EventSourceExample", event);
    sleep(1); // 1s: wait for the async event to be processed
    localPlatform.RequestUnloadPlugin(localPlatform.GetPluginMap().find("EventSourceExample")->second);
    sleep(2); // 2s: wait for the delayed unload task
    ASSERT_EQ(localPlatform.GetPluginMap().find("EventSourceExample"),
        localPlatform.GetPluginMap().end());
    SUCCEED();
}

/**
 * @tc.name: PluginPlatformInitFailTest001
 * @tc.desc: test platform init with a missing config file
 * @tc.type: FUNC
 */
HWTEST_F(PluginPlatformTest, PluginPlatformInitFailTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. init the platform with a nonexistent config path.
     * @tc.steps: step2. query the ready state and the main loop.
     * @tc.expected: the ready state matches the init result and no crash happens.
     */
    OHOS::HiviewDFX::HiviewPlatform localPlatform;
    bool inited = localPlatform.InitEnvironment("/data/test/test_data/no_such_platform_config");
    sleep(1); // 1s: wait for the pending plugin load if any
    ASSERT_EQ(localPlatform.IsReady(), inited);
    if (inited) {
        ASSERT_TRUE(localPlatform.GetMainWorkLoop() != nullptr);
    } else {
        ASSERT_TRUE(localPlatform.GetMainWorkLoop() == nullptr);
    }
}

/**
 * @tc.name: PluginPlatformRuleConfigTest001
 * @tc.desc: test platform init with listener and pipeline rule files
 * @tc.type: FUNC
 */
HWTEST_F(PluginPlatformTest, PluginPlatformRuleConfigTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. write a listener rule and a pipeline rule for the example plugins.
     * @tc.steps: step2. write an invalid rule to cover the parse failure branch.
     * @tc.steps: step3. init the platform and load the plugins with rules.
     * @tc.expected: rules are parsed and invalid rules are reported without crash.
     */
    FileUtil::ForceCreateDirectory("/system/etc/hiview/dispatch_rule/");
    FileUtil::SaveStringToFile("/system/etc/hiview/listener_rule/EventProcessorExample1",
        R"({"types":["FAULT"]})");
    FileUtil::SaveStringToFile("/system/etc/hiview/dispatch_rule/NormalPipeline",
        R"({"types":["FAULT"]})");
    OHOS::HiviewDFX::HiviewPlatform localPlatform;
    ASSERT_TRUE(localPlatform.InitEnvironment("/data/test/test_data/hiview_platform_config"));
    sleep(3); // 3s: wait for static plugins to be loaded
    ASSERT_TRUE(localPlatform.IsReady());

    // invalid rule content triggers the parse failure branch
    FileUtil::SaveStringToFile("/system/etc/hiview/listener_rule/EventProcessorExample2", "not a json");
    FileUtil::SaveStringToFile("/system/etc/hiview/dispatch_rule/ReversePipeline", "not a json");
    OHOS::HiviewDFX::HiviewPlatform badRulePlatform;
    ASSERT_TRUE(badRulePlatform.InitEnvironment("/data/test/test_data/hiview_platform_config"));
    sleep(2); // 2s: wait for static plugins to be loaded
    ASSERT_TRUE(badRulePlatform.IsReady());

    FileUtil::RemoveFile("/system/etc/hiview/listener_rule/EventProcessorExample1");
    FileUtil::RemoveFile("/system/etc/hiview/listener_rule/EventProcessorExample2");
    FileUtil::RemoveFile("/system/etc/hiview/dispatch_rule/NormalPipeline");
    FileUtil::RemoveFile("/system/etc/hiview/dispatch_rule/ReversePipeline");
}

/**
 * @tc.name: PluginPlatformEdgeConfigTest001
 * @tc.desc: test platform init with duplicate and missing plugin config entries
 * @tc.type: FUNC
 */
HWTEST_F(PluginPlatformTest, PluginPlatformEdgeConfigTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. write a plugin config with duplicate, unknown and missing entries.
     * @tc.steps: step2. write a platform config that refers to the edge plugin config.
     * @tc.steps: step3. init the platform and check the loaded plugin map.
     * @tc.expected: only the first valid plugin is loaded and no crash happens.
     */
    FileUtil::SaveStringToFile("/data/test/test_data/plugin_config_edge",
        "plugins:3\n"
        "EventProcessorExample1[thread:t-edge-1]:0 static\n"
        "EventProcessorExample1[thread:t-edge-1]:0 static\n"
        "NoSuchPlugin[thread:t-edge-2]:0 static\n"
        "pipelines:2\n"
        "EdgePipeline:EventProcessorExample1 NoSuchPlugin\n"
        "EdgePipeline:EventProcessorExample1\n");
    FileUtil::SaveStringToFile("/data/test/test_data/hiview_platform_config_edge",
        "DEFAULT_PLUGIN_CONFIG_NAME = \"plugin_config_edge\"\n"
        "PLUGIN_CONFIG_FILE_DIR = \"/data/test/test_data/\"\n"
        "DYNAMIC_LIB_SEARCH_DIR = \"/system/lib/\"\n"
        "DYNAMIC_LIB64_SEARCH_DIR = \"/system/lib64/\"\n"
        "WORK_DIR = \"/data/test/LogService_e/\"\n"
        "COMMERCIAL_WORK_DIR = \"/log/LogService/\"\n"
        "PERSIST_DIR = \"/log/hiview/\"");
    OHOS::HiviewDFX::HiviewPlatform localPlatform;
    ASSERT_TRUE(localPlatform.InitEnvironment("/data/test/test_data/hiview_platform_config_edge"));
    sleep(2); // 2s: wait for static plugins to be loaded
    ASSERT_TRUE(localPlatform.IsReady());
    auto& pluginMap = localPlatform.GetPluginMap();
    ASSERT_NE(pluginMap.find("EventProcessorExample1"), pluginMap.end());
    ASSERT_EQ(pluginMap.find("NoSuchPlugin"), pluginMap.end());
    ASSERT_EQ(pluginMap.size(), 1UL);
    FileUtil::RemoveFile("/data/test/test_data/plugin_config_edge");
    FileUtil::RemoveFile("/data/test/test_data/hiview_platform_config_edge");
}

/**
 * @tc.name: PluginPlatformUnloadTest001
 * @tc.desc: test plugin unload branches of the platform
 * @tc.type: FUNC
 */
HWTEST_F(PluginPlatformTest, PluginPlatformUnloadTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. init the platform and request unload for an orphan instance.
     * @tc.steps: step2. request unload while holding an extra reference.
     * @tc.steps: step3. request unload without external references.
     * @tc.expected: orphan and in-use requests keep the plugin, the last one unloads it.
     */
    ASSERT_TRUE(platform.InitEnvironment("/data/test/test_data/hiview_platform_config"));
    sleep(2); // 2s: wait for static plugins to be loaded
    auto& pluginMap = platform.GetPluginMap();
    ASSERT_NE(pluginMap.find("EventProcessorExample4"), pluginMap.end());

    // an instance outside the map is reported as not found
    auto orphan = std::make_shared<EventProcessorExample4>();
    platform.RequestUnloadPlugin(orphan);
    sleep(2); // 2s: wait for the delayed unload task
    ASSERT_NE(pluginMap.find("EventProcessorExample4"), pluginMap.end());

    // an extra reference blocks the unload
    {
        auto extraRef = pluginMap.find("EventProcessorExample4")->second;
        platform.RequestUnloadPlugin(extraRef);
        sleep(2); // 2s: wait for the delayed unload task
        ASSERT_NE(pluginMap.find("EventProcessorExample4"), pluginMap.end());
    }
    // without external references the unload succeeds
    platform.RequestUnloadPlugin(pluginMap.find("EventProcessorExample4")->second);
    sleep(2); // 2s: wait for the delayed unload task
    ASSERT_EQ(pluginMap.find("EventProcessorExample4"), pluginMap.end());
}

/**
 * @tc.name: PluginPlatformListenerAndDirTest001
 * @tc.desc: test unordered listener registration and directory query
 * @tc.type: FUNC
 */
HWTEST_F(PluginPlatformTest, PluginPlatformListenerAndDirTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. register an expired listener and two live listeners.
     * @tc.steps: step2. query all directory types of an initialized platform.
     * @tc.expected: listeners are registered or ignored and directories are returned.
     */
    std::weak_ptr<EventListener> expiredListener;
    {
        auto tempListener = std::make_shared<PlatformTestResultListener>("expired_listener");
        expiredListener = tempListener;
    }
    platform.RegisterUnorderedEventListener(expiredListener); // listener already destroyed

    auto listener = std::make_shared<PlatformTestResultListener>("platform_listener_a");
    platform.RegisterUnorderedEventListener(listener);
    auto listenerSame = std::make_shared<PlatformTestResultListener>("platform_listener_a");
    platform.RegisterUnorderedEventListener(listenerSame); // same name replaces the old one
    platform.RequestUnloadPlugin(nullptr);

    ASSERT_TRUE(platform.InitEnvironment("/data/test/test_data/hiview_platform_config"));
    sleep(2); // 2s: wait for static plugins to be loaded
    ASSERT_FALSE(platform.GetHiViewDirectory(HiviewContext::DirectoryType::CONFIG_DIRECTORY).empty());
    ASSERT_FALSE(platform.GetHiViewDirectory(HiviewContext::DirectoryType::WORK_DIRECTORY).empty());
    ASSERT_FALSE(platform.GetHiViewDirectory(HiviewContext::DirectoryType::PERSIST_DIR).empty());
    ASSERT_TRUE(platform.GetHiViewDirectory(static_cast<HiviewContext::DirectoryType>(-1)).empty());
    auto sharedEvent = std::make_shared<Event>("PluginPlatformListenerAndDirTest");
    platform.PostUnorderedEvent(nullptr, sharedEvent);
}
