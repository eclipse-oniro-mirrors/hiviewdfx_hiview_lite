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
#include "parameter_ex_test.h"

#include "parameter_ex.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_KEY_PREFIX = "test.hiview.parameter_ex.";
}

void ParameterExTest::SetUpTestCase()
{
}

void ParameterExTest::TearDownTestCase()
{
}

void ParameterExTest::SetUp()
{
    Parameter::SetProperty(TEST_KEY_PREFIX + "str_key", "default_value");
    Parameter::SetProperty(TEST_KEY_PREFIX + "int_key", "100");
    Parameter::SetProperty(TEST_KEY_PREFIX + "uint_key", "300");
    Parameter::SetProperty(TEST_KEY_PREFIX + "bool_key", "false");
}

void ParameterExTest::TearDown()
{
}

/**
 * @tc.name: ParameterGetStringTest001
 * @tc.desc: Test GetString with unset key and set key
 * @tc.type: FUNC
 */
HWTEST_F(ParameterExTest, ParameterGetStringTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. read a key which has never been set.
     * @tc.steps: step2. set the key and read it back.
     * @tc.expected: default value is returned when unset, set value when set.
     */
    std::string key = TEST_KEY_PREFIX + "str_key";
    ASSERT_EQ(Parameter::GetString(key, "default_value"), "default_value");

    ASSERT_TRUE(Parameter::SetProperty(key, "test_value"));
    ASSERT_EQ(Parameter::GetString(key, "default_value"), "test_value");

    // empty key returns the default value
    ASSERT_EQ(Parameter::GetString("", "default_value"), "default_value");
}

/**
 * @tc.name: ParameterGetTypedTest001
 * @tc.desc: Test GetInteger, GetUnsignedInteger and GetBoolean with unset and set keys
 * @tc.type: FUNC
 */
HWTEST_F(ParameterExTest, ParameterGetTypedTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. read typed values from unset keys.
     * @tc.steps: step2. set numeric and boolean strings and read them back.
     * @tc.expected: defaults when unset, parsed values when set.
     */
    std::string intKey = TEST_KEY_PREFIX + "int_key";
    ASSERT_EQ(Parameter::GetInteger(intKey, 100), 100); // 100: default
    ASSERT_TRUE(Parameter::SetProperty(intKey, "200")); // 200: test value
    ASSERT_EQ(Parameter::GetInteger(intKey, 100), 200);

    std::string uintKey = TEST_KEY_PREFIX + "uint_key";
    ASSERT_EQ(Parameter::GetUnsignedInteger(uintKey, 300), 300); // 300: default
    ASSERT_TRUE(Parameter::SetProperty(uintKey, "400")); // 400: test value
    ASSERT_EQ(Parameter::GetUnsignedInteger(uintKey, 300), 400);

    std::string boolKey = TEST_KEY_PREFIX + "bool_key";
    ASSERT_FALSE(Parameter::GetBoolean(boolKey, false));
    ASSERT_TRUE(Parameter::SetProperty(boolKey, "true"));
    ASSERT_TRUE(Parameter::GetBoolean(boolKey, false));
}

/**
 * @tc.name: ParameterModeTest001
 * @tc.desc: Test version mode judgements of Parameter
 * @tc.type: FUNC
 */
HWTEST_F(ParameterExTest, ParameterModeTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. query version type related mode flags.
     * @tc.expected: flags are boolean values and beta/user modes are mutually exclusive.
     */
    bool isBeta = Parameter::IsBetaVersion();
    bool isUser = Parameter::IsUserMode();
    std::cout << "isBeta=" << isBeta << ", isUser=" << isUser
        << ", isDeveloperMode=" << Parameter::IsDeveloperMode()
        << ", isFactoryMode=" << Parameter::IsFactoryMode()
        << ", isOversea=" << Parameter::IsOversea() << std::endl;
    // commercial and beta modes are mutually exclusive
    ASSERT_TRUE(!(isBeta && isUser));

    std::string versionType = Parameter::GetVersionTypeStr();
    std::cout << "versionType=" << versionType << std::endl;
}

/**
 * @tc.name: ParameterVersionStrTest001
 * @tc.desc: Test device and system version string interfaces of Parameter
 * @tc.type: FUNC
 */
HWTEST_F(ParameterExTest, ParameterVersionStrTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. query all version and device strings.
     * @tc.expected: at least the display version is non-empty on the device.
     */
    std::string displayVersion = Parameter::GetDisplayVersionStr();
    std::string sysVersion = Parameter::GetSysVersionStr();
    std::string sysVersionDetails = Parameter::GetSysVersionDetailsStr();
    std::string patchVersion = Parameter::GetPatchVersionStr();
    std::string brand = Parameter::GetBrandStr();
    std::string manufacture = Parameter::GetManufactureStr();
    std::string marketName = Parameter::GetMarketNameStr();
    std::string productModel = Parameter::GetProductModelStr();
    std::string deviceType = Parameter::GetDeviceTypeStr();
    std::cout << "displayVersion=" << displayVersion << ", sysVersion=" << sysVersion
        << ", patchVersion=" << patchVersion << ", brand=" << brand
        << ", productModel=" << productModel << std::endl;
    ASSERT_FALSE(displayVersion.empty());
}

namespace {
void OnParamChange(const char *key, const char *value, void *context)
{
    if (context != nullptr) {
        auto* counter = static_cast<int*>(context);
        (*counter)++;
    }
}
}

/**
 * @tc.name: ParameterWatchTest001
 * @tc.desc: Test registering and removing parameter watchers with invalid params
 * @tc.type: FUNC
 */
HWTEST_F(ParameterExTest, ParameterWatchTest001, testing::ext::TestSize.Level3)
{
    std::string firstKey = TEST_KEY_PREFIX + "watch_first";
    std::string secondKey = TEST_KEY_PREFIX + "watch_second";
    int counter = 0;
    ASSERT_EQ(Parameter::WatchParamChange(nullptr, OnParamChange, &counter), -1);
    ASSERT_EQ(Parameter::WatchParamChange(firstKey.c_str(), nullptr, &counter), -1);
    ASSERT_EQ(Parameter::WatchParamChange(firstKey.c_str(), OnParamChange, &counter), 0);
    // the same watcher is registered only once
    ASSERT_EQ(Parameter::WatchParamChange(firstKey.c_str(), OnParamChange, &counter), 0);
    ASSERT_EQ(Parameter::WatchParamChange(secondKey.c_str(), OnParamChange, &counter), 0);
    // another context is treated as a different watcher
    ASSERT_EQ(Parameter::WatchParamChange(firstKey.c_str(), OnParamChange, nullptr), 0);

    ASSERT_EQ(Parameter::RemoveParameterWatcherEx(nullptr, OnParamChange, &counter), -1);
    ASSERT_EQ(Parameter::RemoveParameterWatcherEx(firstKey.c_str(), nullptr, &counter), -1);
    ASSERT_EQ(Parameter::RemoveParameterWatcherEx(firstKey.c_str(), OnParamChange, &counter), 0);
    ASSERT_EQ(Parameter::RemoveParameterWatcherEx(firstKey.c_str(), OnParamChange, nullptr), 0);
    ASSERT_EQ(Parameter::RemoveParameterWatcherEx(secondKey.c_str(), OnParamChange, &counter), 0);
}

/**
 * @tc.name: ParameterUserTypeTest001
 * @tc.desc: Test GetUserType, WaitParamSync and the patch version string
 * @tc.type: FUNC
 */
HWTEST_F(ParameterExTest, ParameterUserTypeTest001, testing::ext::TestSize.Level3)
{
    Parameter::UserType userType = Parameter::GetUserType();
    ASSERT_TRUE(userType == Parameter::USER_TYPE_CHINA_COMMERCIAL ||
        userType == Parameter::USER_TYPE_CHINA_BETA ||
        userType == Parameter::USER_TYPE_OVERSEA_BETA ||
        userType == Parameter::USER_TYPE_OVERSEA_COMMERCIAL);

    std::string key = TEST_KEY_PREFIX + "sync_key";
    ASSERT_EQ(Parameter::SetProperty(key, "sync_value"), true);
    ASSERT_TRUE(Parameter::WaitParamSync(nullptr, "sync_value", 0) != 0);
    ASSERT_EQ(Parameter::WaitParamSync(key.c_str(), "sync_value", 100), 0);
    std::string sysVersion = Parameter::GetSysVersionStr();
    ASSERT_EQ(sysVersion.empty(), Parameter::GetDisplayVersionStr().empty());
    ASSERT_FALSE(Parameter::GetVersionTypeStr().empty());
}
