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

#ifndef HIVIEW_SMALL_SETTING_OBSERVER_MGR_H
#define HIVIEW_SMALL_SETTING_OBSERVER_MGR_H

#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>

#include "singleton.h"

/**
 * @brief small设备hiview的setting_observer_manager适配层。
 *
 * standard的setting_observer_manager.h依赖ability_runtime的
 * data_ability_observer_stub.h与data_share的uri.h（通过datashare观察
 * settingsdata数据库），small设备裁剪ability_runtime/data_share部件
 * （设计文档【2B】§349）。本头文件提供同接口的最小定义：
 * SettingObserver不再继承DataAbilityObserverStub，改由init参数系统的
 * WatchParameter观察参数变化（见small/setting_observer_manager.cpp）。
 * 使用方（sys_event_repeat_guard.cpp）仅依赖RegisterObserver/
 * UnregisterObserver/GetStringValue，语义保持不变。
 */
namespace OHOS {
namespace HiviewDFX {
class SettingObserver {
public:
    using ObserverCallback = std::function<void(const std::string&)>;
    SettingObserver(const std::string& paramKey, ObserverCallback callback)
        : paramKey_(paramKey), callback_(callback) {}
    ~SettingObserver();

    void OnChange();

private:
    std::string paramKey_;
    ObserverCallback callback_;
};

class SettingObserverManager : public DelayedSingleton<SettingObserverManager> {
DECLARE_DELAYED_SINGLETON(SettingObserverManager);
public:
    bool RegisterObserver(const std::string& paramKey, SettingObserver::ObserverCallback callback);
    bool UnregisterObserver(const std::string& paramKey);
    std::string GetStringValue(const std::string& paramKey, const std::string& defaultVal = "");
    int SetStringValue(const std::string& paramKey, const std::string& paramVal);

private:
    std::shared_ptr<SettingObserver> GetSettingObserver(const std::string& paramKey);

private:
    std::unordered_map<std::string, std::shared_ptr<SettingObserver>> observers_;
    std::mutex observersMutex_;
};
} // namespace HiviewDFX
} // namespace OHOS

#endif // HIVIEW_SMALL_SETTING_OBSERVER_MGR_H
