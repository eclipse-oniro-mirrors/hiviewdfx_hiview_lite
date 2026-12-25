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
#include "parameter_ex.h"
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#include "memory_util.h"
#include "parameter.h"
#include "parameters.h"
#include "sysversion.h"

namespace OHOS {
namespace HiviewDFX {
namespace Parameter {
namespace {
constexpr char PATCH_VERSION[] = "ro.patchversion";
constexpr uint32_t PARAM_WATCH_POLL_INTERVAL_MS = 1000; // 1s

struct ParamWatchItem {
    std::string key;
    ParameterChgPtr callback = nullptr;
    void* context = nullptr;
    std::string lastValue;
};

// The lite parameter client does not provide a watch interface, so use polling to simulate parameter change
// notifications.
class ParamWatcher {
public:
    static ParamWatcher& GetInstance()
    {
        static ParamWatcher instance;
        return instance;
    }

    int Add(const char* key, ParameterChgPtr callback, void* context)
    {
        if (key == nullptr || callback == nullptr) {
            return -1;
        }
        std::lock_guard<std::mutex> lifeLock(lifecycleMutex_);
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& item : items_) {
            if (item.key == key && item.callback == callback && item.context == context) {
                return 0;
            }
        }
        ParamWatchItem item;
        item.key = key;
        item.callback = callback;
        item.context = context;
        item.lastValue = GetString(item.key, "");
        items_.emplace_back(std::move(item));
        if (!thread_.joinable()) {
            stop_ = false;
            thread_ = std::thread([this]() { Loop(); });
        }
        return 0;
    }

    int Remove(const char* key, ParameterChgPtr callback, void* context)
    {
        if (key == nullptr || callback == nullptr) {
            return -1;
        }
        std::lock_guard<std::mutex> lifeLock(lifecycleMutex_);
        bool needJoin = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto iter = std::remove_if(items_.begin(), items_.end(), [&](const ParamWatchItem& item) {
                return item.key == key && item.callback == callback && item.context == context;
            });
            items_.erase(iter, items_.end());
            if (items_.empty() && thread_.joinable()) {
                stop_ = true;
                cv_.notify_all();
                needJoin = true;
            }
        }
        if (needJoin) {
            thread_.join();
        }
        return 0;
    }

private:
    ParamWatcher() = default;
    ~ParamWatcher()
    {
        std::lock_guard<std::mutex> lifeLock(lifecycleMutex_);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
            cv_.notify_all();
        }
        if (thread_.joinable()) {
            thread_.join();
        }
    }

    void Loop()
    {
        (void)MemoryUtil::DisableThreadCache();
        (void)MemoryUtil::DisableDelayFree();
        std::unique_lock<std::mutex> lock(mutex_);
        while (!stop_) {
            cv_.wait_for(lock, std::chrono::milliseconds(PARAM_WATCH_POLL_INTERVAL_MS),
                [this]() { return stop_; });
            if (stop_) {
                break;
            }
            for (auto& item : items_) {
                std::string value = GetString(item.key, "");
                if (value == item.lastValue) {
                    continue;
                }
                item.lastValue = value;
                item.callback(item.key.c_str(), value.c_str(), item.context);
            }
        }
    }

private:
    std::mutex lifecycleMutex_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::vector<ParamWatchItem> items_;
    std::thread thread_;
    bool stop_ = false;
};
} // namespace
std::string GetString(const std::string& key, const std::string& defaultValue)
{
    return OHOS::system::GetParameter(key, defaultValue);
}

int64_t GetInteger(const std::string& key, const int64_t defaultValue)
{
    return OHOS::system::GetIntParameter(key, defaultValue);
}

uint64_t GetUnsignedInteger(const std::string& key, const uint64_t defaultValue)
{
    return OHOS::system::GetUintParameter(key, defaultValue);
}

bool GetBoolean(const std::string& key, const bool defaultValue)
{
    return OHOS::system::GetBoolParameter(key, defaultValue);
}

bool SetProperty(const std::string& key, const std::string& defaultValue)
{
    return OHOS::system::SetParameter(key, defaultValue);
}

int WaitParamSync(const char *key, const char *value, int timeout)
{
    return WaitParameter(key, value, timeout);
}

int WatchParamChange(const char *keyPrefix, ParameterChgPtr callback, void *context)
{
    return ParamWatcher::GetInstance().Add(keyPrefix, callback, context);
}

int RemoveParameterWatcherEx(const char *keyPrefix, ParameterChgPtr callback, void *context)
{
    return ParamWatcher::GetInstance().Remove(keyPrefix, callback, context);
}

std::string GetDisplayVersionStr()
{
    const char *displayVersion = GetDisplayVersion();
    if (displayVersion == nullptr) {
        return "";
    }
    return std::string(displayVersion);
}

bool IsBetaVersion()
{
    static bool isBetaVersion = GetString(KEY_HIVIEW_VERSION_TYPE, "unknown").find("beta") != std::string::npos;
    return isBetaVersion;
}

bool IsDeveloperMode()
{
    return GetBoolean(KEY_DEVELOPER_MODE_STATE, false);
}

bool IsFactoryMode()
{
    static bool isFactoryMode = (GetString("const.runmode", "") == "factory");
    return isFactoryMode;
}

bool IsOversea()
{
    // if param not been set, take it as china version
    static bool isOversea = (GetString("const.global.region", "CN") != "CN");
    return isOversea;
}

UserType GetUserType()
{
    if (IsOversea()) {
        return IsBetaVersion() ? USER_TYPE_OVERSEA_BETA : USER_TYPE_OVERSEA_COMMERCIAL;
    } else {
        return IsBetaVersion() ? USER_TYPE_CHINA_BETA : USER_TYPE_CHINA_COMMERCIAL;
    }
}

bool IsUserMode()
{
    return OHOS::system::GetParameter(KEY_IS_DEBUGGABLE, "0") == "0";
}

std::string GetDeviceTypeStr()
{
    static std::string deviceType = OHOS::system::GetDeviceType();
    return deviceType;
}

std::string GetBrandStr()
{
    const char *brand = GetBrand();
    if (brand == nullptr) {
        return "";
    }
    return std::string(brand);
}

std::string GetManufactureStr()
{
    const char *manufacture = GetManufacture();
    if (manufacture == nullptr) {
        return "";
    }
    return std::string(manufacture);
}

std::string GetMarketNameStr()
{
    const char *marketName = GetMarketName();
    if (marketName == nullptr) {
        return "";
    }
    return std::string(marketName);
}

std::string GetSysVersionStr()
{
    std::string displayedVersionStr = Parameter::GetDisplayVersionStr();
    auto pos = displayedVersionStr.find(' ');
    if (pos == displayedVersionStr.npos) {
        return displayedVersionStr;
    }
    return displayedVersionStr.substr(pos + 1, displayedVersionStr.size());
}

std::string GetProductModelStr()
{
    const char *productModel = GetProductModel();
    if (productModel == nullptr) {
        return "";
    }
    return std::string(productModel);
}

std::string GetSysVersionDetailsStr()
{
    std::string sysVersionDetails = std::to_string(GetMajorVersion());
    sysVersionDetails += ".";
    sysVersionDetails += std::to_string(GetSeniorVersion());
    sysVersionDetails += ".";
    sysVersionDetails += std::to_string(GetFeatureVersion());
    return sysVersionDetails;
}

std::string GetVersionTypeStr()
{
    return IsBetaVersion() ? "Beta" : "Commercial";
}

std::string GetPatchVersionStr()
{
    return GetString(PATCH_VERSION, "");
}
} // namespace Parameter
} // namespace HiviewDFX
} // namespace OHOS
