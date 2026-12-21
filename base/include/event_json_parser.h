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

#ifndef HIVIEW_PLUGINS_EVENT_SERVICE_INCLUDE_EVENT_JSON_PARSER_H
#define HIVIEW_PLUGINS_EVENT_SERVICE_INCLUDE_EVENT_JSON_PARSER_H

#include <cstdint>
#include <functional>
#include <limits>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "json/json.h"
#include "singleton.h"
#include "sys_event.h"
#include "domain_json_parser.h"

namespace OHOS {
namespace HiviewDFX {
inline constexpr uint8_t INVALID_EVENT_TYPE = std::numeric_limits<uint8_t>::max();
inline constexpr uint8_t DEFAULT_EVENT_TYPE = 0;
inline constexpr uint8_t DEFAULT_PRIVACY = 4;
inline constexpr uint8_t DEFAULT_PRESERVE_VAL = 1;
inline constexpr int16_t DEFAULT_REPORT_INTERVAL = 0;
inline constexpr uint8_t MINOR_LEVEL_VAL = 0;
inline constexpr uint8_t CRITICAL_LEVEL_VAL = 1;
inline constexpr int16_t SYS_EVENT_DEF_MAP_MAX_SIZE = 3000;
inline constexpr char MINOR_LEVEL_STR[] = "MINOR";
inline constexpr char CRITICAL_LEVEL_STR[] = "CRITICAL";

#pragma pack(push, 1)
struct KeyConfig {
    uint8_t type : 2;
    uint8_t level : 1;
    uint8_t privacy : 3;
    uint8_t preserve : 1;

    KeyConfig() : type(DEFAULT_EVENT_TYPE), level(MINOR_LEVEL_VAL), privacy(DEFAULT_PRIVACY),
        preserve(DEFAULT_PRESERVE_VAL) {}

    uint8_t GetType() const
    {
        return type + 1; // 1: for hisysevent type enum
    }

    std::string GetLevel() const
    {
        return level == CRITICAL_LEVEL_VAL ? CRITICAL_LEVEL_STR : MINOR_LEVEL_STR;
    }
};
#pragma pack(pop)

#pragma pack(push, 1)
struct BaseInfo {
    std::shared_ptr<std::string> tag = nullptr;
    KeyConfig keyConfig;
    int16_t reportInterval = DEFAULT_REPORT_INTERVAL;
};
#pragma pack(pop)

using NAME_INFO_MAP = std::unordered_map<std::string, std::optional<BaseInfo>>;
using DOMAIN_INFO_MAP = std::unordered_map<std::string, NAME_INFO_MAP>;
using JSON_VALUE_LOOP_HANDLER = std::function<void(const std::string&, const Json::Value&)>;

class EventJsonParser : public DelayedSingleton<EventJsonParser> {
DECLARE_DELAYED_SINGLETON(EventJsonParser);

public:
    std::string GetTagByDomainAndName(const std::string& domain, const std::string& name);
    uint8_t GetTypeByDomainAndName(const std::string& domain, const std::string& name);
    bool GetPreserveByDomainAndName(const std::string& domain, const std::string& name);
    void OnConfigUpdate();
    std::optional<BaseInfo> GetDefinedBaseInfoByDomainName(const std::string& domain, const std::string& name);
    void ReadDefFile();

private:
    bool HasIntMember(const Json::Value& jsonObj, const std::string& name) const;
    bool HasUIntMember(const Json::Value& jsonObj, const std::string& name) const;
    bool HasStringMember(const Json::Value& jsonObj, const std::string& name) const;
    void InitEventInfoMapRef(const Json::Value& jsonObj, JSON_VALUE_LOOP_HANDLER handler) const;
    BaseInfo ParseBaseConfig(const Json::Value& eventNameJson) const;
    NAME_INFO_MAP ParseEventNameConfig(const std::string& domain, const Json::Value& domainJson) const;

private:
    mutable std::mutex defMtx_;
    std::shared_ptr<DOMAIN_INFO_MAP> sysEventDefMap_ = nullptr;
    std::unique_ptr<DomainJsonParser> domainJsonParser_ = nullptr;
    uint16_t sysEventDefMapCap_ = 0;
}; // EventJsonParser
} // namespace HiviewDFX
} // namespace OHOS
#endif
