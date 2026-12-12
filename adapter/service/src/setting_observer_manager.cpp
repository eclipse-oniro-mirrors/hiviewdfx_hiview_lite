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

// 裁剪说明（design 4.6.1）：standard的setting_observer_manager.cpp通过datashare观察
// settingsdata数据库（datashare:///com.ohos.settingsdata），依赖ability_runtime/data_share
// /relational_store部件，small设备全部裁剪。本文件为small适配实现：改用init参数系统
// （GetParameter读取键值；注意small版libbegetutil未实现WatchParameter，参数变化
// 观察已裁剪为不支持，见parameter_ex.cpp），hiview_ue_switch_enable等设置项以系统参数
// 形式读写，语义与standard保持一致。

#include "setting_observer_manager.h"

#include "hiview_logger.h"
#include "parameter.h"
#include "parameter_ex.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("HiView-SettingObserverManager");
namespace {
constexpr int SUCCEED_TO_OPT = 0;
constexpr int INVALID_HANDLER = -1;
constexpr int FAILED_TO_OPT = -2;

void WatchParamCallback(const char* key, const char* value, void* context)
{
    auto* observer = static_cast<SettingObserver*>(context);
    if (observer != nullptr) {
        observer->OnChange();
    }
}
}

SettingObserver::~SettingObserver()
{
    Parameter::RemoveParameterWatcherEx(paramKey_.c_str(), WatchParamCallback, this);
}

void SettingObserver::OnChange()
{
    if (callback_ != nullptr) {
        callback_(paramKey_);
    }
}

SettingObserverManager::SettingObserverManager()
{
}

SettingObserverManager::~SettingObserverManager()
{
}

bool SettingObserverManager::RegisterObserver(const std::string& paramKey,
    SettingObserver::ObserverCallback callback)
{
    std::lock_guard<std::mutex> lock(observersMutex_);
    auto observer = GetSettingObserver(paramKey);
    if (observer != nullptr) {
        HIVIEW_LOGI("observer has been registered with key %{public}s", paramKey.c_str());
        UnregisterObserver(paramKey);
    }
    observer = std::make_shared<SettingObserver>(paramKey, callback);
    if (Parameter::WatchParamChange(paramKey.c_str(), WatchParamCallback, observer.get()) != 0) {
        HIVIEW_LOGE("failed to watch parameter with key %{public}s", paramKey.c_str());
        return false;
    }
    observers_[paramKey] = observer;
    HIVIEW_LOGI("succeed to register observer with key %{public}s", paramKey.c_str());
    return true;
}

bool SettingObserverManager::UnregisterObserver(const std::string& paramKey)
{
    std::lock_guard<std::mutex> lock(observersMutex_);
    auto observer = GetSettingObserver(paramKey);
    if (observer == nullptr) {
        HIVIEW_LOGI("observer not found with key %{public}s", paramKey.c_str());
        return true;
    }
    observers_.erase(paramKey);
    return true;
}

std::string SettingObserverManager::GetStringValue(const std::string& paramKey, const std::string& defaultVal)
{
    return Parameter::GetString(paramKey, defaultVal);
}

int SettingObserverManager::SetStringValue(const std::string& paramKey, const std::string& paramVal)
{
    if (Parameter::SetProperty(paramKey, paramVal)) {
        return SUCCEED_TO_OPT;
    }
    HIVIEW_LOGE("failed to set %{public}s:%{public}s", paramKey.c_str(), paramVal.c_str());
    return FAILED_TO_OPT;
}

std::shared_ptr<SettingObserver> SettingObserverManager::GetSettingObserver(const std::string& paramKey)
{
    auto iter = observers_.find(paramKey);
    if (iter != observers_.end()) {
        return iter->second;
    }
    return nullptr;
}
} // HiviewDFX
} // OHOS
