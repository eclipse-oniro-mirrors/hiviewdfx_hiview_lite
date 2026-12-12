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
#include "setting_observer_manager_test.h"

#include <string>

#include "setting_observer_manager.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
constexpr int SUCCEED_TO_OPT = 0;
}

/**
 * @tc.name: SettingObserverOnChangeTest001
 * @tc.desc: test SettingObserver OnChange invokes callback with correct key
 * @tc.type: FUNC
 */
HWTEST_F(SettingObserverManagerTest, SettingObserverOnChangeTest001, TestSize.Level3)
{
    std::string receivedKey;
    // small适配：SettingObserver不再继承DataAbilityObserverStub（无sptr体系），
    // 与adapter/service/include/setting_observer_manager.h一致改用std::shared_ptr持有
    auto observer = std::make_shared<SettingObserver>("test_key",
        [&receivedKey](const std::string& key) { receivedKey = key; });
    observer->OnChange();
    ASSERT_EQ(receivedKey, "test_key");
}

/**
 * @tc.name: SettingObserverManagerGetStringValueTest001
 * @tc.desc: test GetStringValue returns default value when param not set
 * @tc.type: FUNC
 */
HWTEST_F(SettingObserverManagerTest, SettingObserverManagerGetStringValueTest001, TestSize.Level3)
{
    auto val = SettingObserverManager::GetInstance()->GetStringValue("nonexistent_key", "default_val");
    ASSERT_EQ(val, "default_val");

    val = SettingObserverManager::GetInstance()->GetStringValue("", "default_val");
    ASSERT_EQ(val, "default_val");
}

/**
 * @tc.name: SettingObserverManagerRegisterObserverTest001
 * @tc.desc: test RegisterObserver
 * @tc.type: FUNC
 */
HWTEST_F(SettingObserverManagerTest, SettingObserverManagerRegisterObserverTest001, TestSize.Level3)
{
    // small适配：libbegetutil未提供WatchParameter实现（见base/utility/parameter_ex.cpp），
    // 参数变化观察裁剪为不支持，RegisterObserver恒返回false（配置开关读初值生效）
    bool ret = SettingObserverManager::GetInstance()->RegisterObserver("test_register_key",
        [](const std::string&) {});
    ASSERT_FALSE(ret);

    // 未注册成功时UnregisterObserver仍返回true（幂等语义与standard一致）
    ret = SettingObserverManager::GetInstance()->UnregisterObserver("test_register_key");
    ASSERT_TRUE(ret);
}

/**
 * @tc.name: SettingObserverManagerSetStringValueTest001
 * @tc.desc: test SetStringValue writes param and read back
 * @tc.type: FUNC
 */
HWTEST_F(SettingObserverManagerTest, SettingObserverManagerSetStringValueTest001, TestSize.Level3)
{
    // small适配：standard版datashare不可用返回-2；small版改用init参数系统
    // SetProperty可写（测试进程具备参数写权限），成功返回0且可读回
    int ret = SettingObserverManager::GetInstance()->SetStringValue("test_set_key", "test_value");
    ASSERT_EQ(ret, SUCCEED_TO_OPT);
    auto val = SettingObserverManager::GetInstance()->GetStringValue("test_set_key", "");
    ASSERT_EQ(val, "test_value");
}
