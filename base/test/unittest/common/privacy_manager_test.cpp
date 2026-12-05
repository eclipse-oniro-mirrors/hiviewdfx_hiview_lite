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
#include "privacy_manager_test.h"

#include "privacy_manager.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace OHOS {
namespace HiviewDFX {
// lite仓无i_privacy_controller.cpp（standard侧实现在此文件），基类两个非纯虚
// 函数仅有声明，为满足测试链接的vtable/typeinfo在此提供定义
void IPrivacyController::OnConfigUpdate()
{
}

bool IPrivacyController::IsUeEnabled()
{
    return true;
}
} // namespace HiviewDFX
} // namespace OHOS

namespace {

// 手写mock（gmock_lite与lite unittest的gtest库ABI不一致，避免混链）
class MockPrivacyController : public IPrivacyController {
public:
    bool IsAllowed(const std::string& domain, uint8_t type, const std::string& level,
        uint8_t privacy) override
    {
        allowedCallCnt_++;
        return allowed_;
    }
    bool IsAllowed(uint8_t level, uint8_t privacy) override
    {
        allowed2CallCnt_++;
        return allowed_;
    }
    bool IsPrivacyAllowed(uint8_t privacy) override
    {
        privacyCallCnt_++;
        return allowed_;
    }
    bool IsBundleNameInList(const std::string& bundleName, const std::string& allowListFile) override
    {
        listCallCnt_++;
        return inList_;
    }
    void OnConfigUpdate() override
    {
        updateCnt_++;
    }
    bool IsUeEnabled() override
    {
        return ueEnabled_;
    }

    bool allowed_ = false;
    bool inList_ = false;
    bool ueEnabled_ = false;
    int allowedCallCnt_ = 0;
    int allowed2CallCnt_ = 0;
    int privacyCallCnt_ = 0;
    int listCallCnt_ = 0;
    int updateCnt_ = 0;
};
}

void PrivacyManagerTest::SetUpTestCase()
{
}

void PrivacyManagerTest::TearDownTestCase()
{
}

void PrivacyManagerTest::SetUp()
{
}

void PrivacyManagerTest::TearDown()
{
    // reset the global controller to avoid polluting other test cases
    PrivacyManager::SetPrivacyController(nullptr);
}

/**
 * @tc.name: PrivacyManagerDefaultTest001
 * @tc.desc: all interfaces fall back to the default branch when no controller is registered
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(PrivacyManagerTest, PrivacyManagerDefaultTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. call each interface without a registered controller.
     * @tc.expected: allowed interfaces return true, list lookup returns false.
     */
    PrivacyManager::SetPrivacyController(nullptr);
    ASSERT_TRUE(PrivacyManager::IsAllowed("DEMO", 1, "MINOR", 1));
    ASSERT_TRUE(PrivacyManager::IsAllowed(1, 1));
    ASSERT_TRUE(PrivacyManager::IsPrivacyAllowed(1));
    ASSERT_TRUE(PrivacyManager::IsUeEnabled());
    ASSERT_FALSE(PrivacyManager::IsBundleNameInList("com.demo.app", "/data/test/not_exist_list"));
    // no crash on empty update
    PrivacyManager::OnConfigUpdate();
}

/**
 * @tc.name: PrivacyManagerControllerTest001
 * @tc.desc: each interface forwards to the registered privacy controller
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(PrivacyManagerTest, PrivacyManagerControllerTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. register a mock controller with expected returns.
     * @tc.steps: step2. invoke each interface of PrivacyManager.
     * @tc.expected: results and call counts equal the controller behavior.
     */
    auto controller = std::make_shared<MockPrivacyController>();
    PrivacyManager::SetPrivacyController(controller);
    controller->allowed_ = false;
    controller->inList_ = true;
    controller->ueEnabled_ = false;

    ASSERT_FALSE(PrivacyManager::IsAllowed("DEMO", 1, "MINOR", 1));
    ASSERT_FALSE(PrivacyManager::IsAllowed(1, 1));
    ASSERT_FALSE(PrivacyManager::IsPrivacyAllowed(1));
    ASSERT_TRUE(PrivacyManager::IsBundleNameInList("com.demo.app", "/data/test/list"));
    ASSERT_FALSE(PrivacyManager::IsUeEnabled());

    PrivacyManager::OnConfigUpdate();
    ASSERT_EQ(controller->updateCnt_, 1);
    ASSERT_EQ(controller->allowedCallCnt_, 1);
    ASSERT_EQ(controller->allowed2CallCnt_, 1);
    ASSERT_EQ(controller->privacyCallCnt_, 1);
    ASSERT_EQ(controller->listCallCnt_, 1);
}

/**
 * @tc.name: PrivacyManagerControllerTest002
 * @tc.desc: register a nullptr controller to restore the default branch
 * @tc.type: FUNC
 * @tc.require:
 */
HWTEST_F(PrivacyManagerTest, PrivacyManagerControllerTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. register a controller, then reset it to nullptr.
     * @tc.expected: interfaces fall back to the default branch again.
     */
    auto controller = std::make_shared<MockPrivacyController>();
    controller->ueEnabled_ = false;
    PrivacyManager::SetPrivacyController(controller);
    ASSERT_FALSE(PrivacyManager::IsUeEnabled());

    PrivacyManager::SetPrivacyController(nullptr);
    ASSERT_TRUE(PrivacyManager::IsUeEnabled());
    ASSERT_FALSE(PrivacyManager::IsBundleNameInList("com.demo.app", "/data/test/list"));
    // controller is no longer invoked after reset
    ASSERT_EQ(controller->updateCnt_, 0);
}
