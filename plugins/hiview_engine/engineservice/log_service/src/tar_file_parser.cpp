/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: parse tar file
 * Create: 2022-05-06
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

#include "tar_file_parser.h"

#include <charconv>
#include <climits>
#include <fstream>
#include <regex>
#include <securec.h>

#include "engine_common_utils.h"
#include "engine_utils.h"
#include "file_util.h"
#include "hiview_logger.h"
#include "cjson_util.h"
#include "privacy_manager.h"
#include "string_util.h"

namespace OHOS::HiviewDFX {
DEFINE_LOG_TAG("TarFileParser");
namespace {
constexpr int BLOCK_SIZE = 512;
constexpr int MAX_BLOCK_NUM = 100;
constexpr char ITEM_KEY_IMPORT[] = "import";
constexpr char ITEM_KEY_SWITCH[] = "switch";
constexpr char ITEM_KEY_ON[] = "on";
constexpr char ITEM_KEY_OFF[] = "off";
constexpr char ITEM_KEY_LOGS[] = "logs";
constexpr char ITEM_KEY_MAXQUOTA[] = "maxquota";
constexpr char ITEM_KEY_PATH[] = "path";
constexpr char ITEM_KEY_RUN[] = "run";
constexpr char ITEM_KEY_DIR[] = "dir";
constexpr char ITEM_KEY_PATTERN[] = "pattern";
constexpr char ITEM_KEY_OPTION[] = "option";
constexpr char ITEM_KEY_EXTRAKEY[] = "extrakey";
constexpr char ITEM_KEY_OUTPUT[] = "output";
constexpr char ITEM_KEY_PROTECT_TIME[] = "protectTime";
constexpr char ITEM_KEY_LEVEL[] = "level";
constexpr char ITEM_KEY_PRIVACY[] = "privacy";
constexpr char ITEM_SLEEP_TIME[] = "sleepTime";
}

template<typename T>
T ConvertStringToNumber(const std::string& str, T defaultValue)
{
    T value = defaultValue;
    auto result = std::from_chars(str.c_str(), str.c_str() + str.size(), value);
    if (result.ec != std::errc()) {
        return defaultValue;
    }
    return value;
}

uint64_t GetTagNumberValue(const std::string &tagStr, const std::string &optionValue)
{
    std::regex regexPattern(".*?" + tagStr + "(\\d+).*?");
    std::smatch matchResult;
    if (std::regex_match(optionValue, matchResult, regexPattern)) {
        std::string value = matchResult[1];
        return static_cast<uint64_t>(ConvertStringToNumber(value, 0));
    }
    return 0;
}

void GetTagNumberRangeValue(const std::string &tagStr,
    const std::string &optionValue, uint16_t &lValue, uint16_t &rValue)
{
    std::regex regexPattern("^" + tagStr + "(\\d+)_(\\d+)$");
    std::smatch matchResult;
    if (std::regex_match(optionValue, matchResult, regexPattern)) {
        lValue = static_cast<uint16_t>(ConvertStringToNumber(std::string(matchResult[1]), 0)); // first number
        rValue = static_cast<uint16_t>(ConvertStringToNumber(std::string(matchResult[2]), 0)); // second number
    }
}

std::string UnifyDirPath(const std::string& filePath, bool isDir)
{
    if (filePath.empty()) {
        return "";
    }
    std::string resultPath = filePath;
    if (resultPath[0] != '/' && resultPath[0] != '#') { // no slash and not placeholder
        resultPath = "/" + resultPath;
    }
    if (isDir && resultPath[resultPath.size() - 1] != '/') {
        resultPath.append("/");
    }
    return resultPath;
}

std::vector<std::string> GetLogTemplates(const cJSON* jsonRoot)
{
    std::vector<std::string> templates;
    cJSON* jsonImports = CJsonUtil::GetArrayValue(jsonRoot, ITEM_KEY_IMPORT);
    if (jsonImports == nullptr) {
        return templates;
    }
    cJSON* jsonImport = nullptr;
    cJSON_ArrayForEach(jsonImport, jsonImports) {
        if (cJSON_IsString(jsonImport)) {
            std::string templateStr = cJSON_GetStringValue(jsonImport);
            templates.push_back(templateStr);
        }
    }
    return templates;
}

TarFileParser::TarFileParser(const std::string& indexFilePath, const std::string& tarFilePath,
    bool needCheckPrivacyLevel)
    : indexFilePath(indexFilePath), tarFilePath(tarFilePath),
    needCheckPrivacyLevel(needCheckPrivacyLevel)
{
}

void TarFileParser::GetLogConfigInfo(const std::vector<std::string>& index,
    std::unordered_map<std::string, std::string>& logConfigInfoMap)
{
    if (!FileUtil::FileExists(indexFilePath) || !FileUtil::FileExists(tarFilePath)) {
        HIVIEW_LOGE("target file not exists");
        return;
    }

    std::unordered_map<std::string, std::pair<int, int>> blockRangeMap;
    GetPosByKey(index, blockRangeMap);
    GetFileInfoFromTar(blockRangeMap, logConfigInfoMap);
}

void TarFileParser::GetPosByKey(const std::vector<std::string>& key,
    std::unordered_map<std::string, std::pair<int, int>>& blockRangeMap)
{
    cJSON* jsonRoot = CJsonUtil::ParseJsonRoot(indexFilePath);
    if (jsonRoot == nullptr) {
        HIVIEW_LOGE("jsonRoot empty");
        return;
    }

    for (auto& logId : key) {
        cJSON* jsonLogId = CJsonUtil::GetArrayValue(jsonRoot, logId.c_str());
        // only 2 numbers, mean startPos and blockNum
        constexpr int BLOCK_RANGE_ITEM_CNT = 2;
        if (jsonLogId == nullptr || cJSON_GetArraySize(jsonLogId) != BLOCK_RANGE_ITEM_CNT) {
            continue;
        }
        cJSON* jsonStartPos = cJSON_GetArrayItem(jsonLogId, 0); // first number is start position
        if (jsonStartPos == nullptr || !cJSON_IsNumber(jsonStartPos)) {
            continue;
        }
        int startPos = static_cast<int>(cJSON_GetNumberValue(jsonStartPos));

        cJSON* jsonBlockNum = cJSON_GetArrayItem(jsonLogId, 1); // second number is block number
        if (jsonBlockNum == nullptr || !cJSON_IsNumber(jsonBlockNum)) {
            continue;
        }
        int blockNum = static_cast<int>(cJSON_GetNumberValue(jsonBlockNum));
        if (blockNum > MAX_BLOCK_NUM) {
            HIVIEW_LOGE("block num error: %{public}d", blockNum);
            continue;
        }
        blockRangeMap.insert(std::make_pair(logId, std::make_pair(startPos, blockNum)));
    }
    cJSON_Delete(jsonRoot);
}

void TarFileParser::GetFileInfoFromTar(std::unordered_map<std::string, std::pair<int, int>>& blockRangeMap,
    std::unordered_map<std::string, std::string>& logConfigInfoMap)
{
    FILE* tarFile = fopen(tarFilePath.c_str(), "rb");
    if (tarFile == nullptr) {
        HIVIEW_LOGE("can not open file");
        return;
    }

    int startPos;
    int blockNum;
    for (auto& idBlockRange : blockRangeMap) {
        startPos = idBlockRange.second.first;
        blockNum = idBlockRange.second.second;
        if (fseek(tarFile, startPos * BLOCK_SIZE, SEEK_SET) != 0) {
            HIVIEW_LOGE("empty log info");
            continue;
        }

        size_t blockSize = static_cast<size_t>(blockNum * BLOCK_SIZE);
        char *buffer = new char[blockSize + 1];
        (void)memset_s(buffer, blockSize + 1, 0, blockSize + 1);
        auto size = fread(buffer, sizeof(char), blockSize, tarFile);
        if (size == blockSize) {
            logConfigInfoMap[idBlockRange.first] = buffer;
        } else {
            HIVIEW_LOGE("empty log info");
        }
        delete[] buffer;
    }
    if (fclose(tarFile) != 0) {
        HIVIEW_LOGE("failed to close tar file");
    }
}

void TarFileParser::GetMaxQuotaByIndex(const std::vector<std::string>& index,
    std::unordered_map<std::string, uint32_t>& maxQuotaMap)
{
    std::unordered_map<std::string, std::string> logConfigInfoMap;
    GetLogConfigInfo(index, logConfigInfoMap);
    for (auto& id : index) {
        if (logConfigInfoMap.find(id) != logConfigInfoMap.end()) {
            cJSON* jsonRoot = cJSON_Parse(logConfigInfoMap[id].c_str());
            if (jsonRoot == nullptr) {
                maxQuotaMap[id] = UINT32_MAX;
                continue;
            }
            double maxQuota = 0;
            if (!CJsonUtil::GetNumberMemberValue(jsonRoot, ITEM_KEY_MAXQUOTA, maxQuota)) {
                maxQuotaMap[id] = UINT32_MAX;
            } else {
                maxQuotaMap[id] = static_cast<uint32_t>(maxQuota);
            }
            cJSON_Delete(jsonRoot);
        } else {
            maxQuotaMap[id] = UINT32_MAX;
        }
    }
}

void TarFileParser::GetLogItemsByIndex(const std::vector<std::string>& index,
    std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap)
{
    std::unordered_map<std::string, std::string> logConfigInfoMap;
    GetLogConfigInfo(index, logConfigInfoMap);
    GetLogItems(logConfigInfoMap, logItemsMap);
}

void TarFileParser::GetSwitchItemsByIndex(const std::vector<std::string>& index,
    std::unordered_map<std::string, std::list<SwitchAttributes>>& switchItemsMap)
{
    std::unordered_map<std::string, std::string> logConfigInfoMap;
    GetLogConfigInfo(index, logConfigInfoMap);
    GetSwitchItems(logConfigInfoMap, switchItemsMap);
}

void TarFileParser::GetSwitchItems(std::unordered_map<std::string, std::string>& logConfigInfoMap,
    std::unordered_map<std::string, std::list<SwitchAttributes>>& switchItemsMap)
{
    for (auto& logInfo : logConfigInfoMap) {
        std::list<SwitchAttributes> switchItems;
        cJSON* jsonRoot = cJSON_Parse(logInfo.second.c_str());
        if (jsonRoot == nullptr) {
            HIVIEW_LOGI("no valid log info.");
            switchItemsMap.insert(std::make_pair(logInfo.first, switchItems));
            continue;
        }

        cJSON* jsonSwitchs = CJsonUtil::GetArrayValue(jsonRoot, ITEM_KEY_SWITCH);
        if (jsonSwitchs == nullptr) {
            HIVIEW_LOGI("no valid log info.");
            cJSON_Delete(jsonRoot);
            switchItemsMap.insert(std::make_pair(logInfo.first, switchItems));
            continue;
        }

        SwitchAttributes switchAttributes;
        cJSON* jsonSwitch = nullptr;
        cJSON_ArrayForEach(jsonSwitch, jsonSwitchs) {
            std::string keyOn, keyOff, keyPath;
            if (!CJsonUtil::GetStringMemberValue(jsonSwitch, ITEM_KEY_ON, keyOn) ||
                !CJsonUtil::GetStringMemberValue(jsonSwitch, ITEM_KEY_OFF, keyOff) ||
                !CJsonUtil::GetStringMemberValue(jsonSwitch, ITEM_KEY_PATH, keyPath)) {
                continue;
            }
            InitSwitchAttributes(switchAttributes);
            switchAttributes.switchPath = keyPath;
            if (switchAttributes.switchPath.find("/") == 0) {
                switchAttributes.switchType = NODE_TYPE_SWITCH;
            } else {
                switchAttributes.switchType = PARAM_TYPE_SWITCH;
            }
            switchAttributes.onValue = keyOn;
            switchAttributes.offValue = keyOff;
            switchItems.push_back(switchAttributes);
        }
        switchItemsMap.insert(std::make_pair(logInfo.first, switchItems));
        cJSON_Delete(jsonRoot);
    }
}

std::list<LogItemPtr> TarFileParser::GetLogItemsFromJson(const cJSON* jsonRoot)
{
    std::list<LogItemPtr> logItems;
    cJSON* jsonLogs = CJsonUtil::GetArrayValue(jsonRoot, ITEM_KEY_LOGS);
    if (jsonLogs == nullptr) {
        return logItems;
    }
    LogPathAttributes logPathAttributes;
    cJSON* jsonlog = nullptr;
    cJSON_ArrayForEach(jsonlog, jsonLogs) {
        InitLogPathAttributes(logPathAttributes);
        AnalyseLogPathAttribute(logPathAttributes, jsonlog);
        if (logPathAttributes.logPathType == UNKNOWN_LOG_PATH) {
            continue;
        }
        if (needCheckPrivacyLevel &&
            !PrivacyManager::IsAllowed(logPathAttributes.level, logPathAttributes.privacy)) {
            continue;
        }
        LogItemPtr logItem = ConvertToLogItem(logPathAttributes);
        if (logItem != nullptr) {
            logItems.push_back(logItem);
        }
    }
    return logItems;
}

void TarFileParser::GetLogItems(const std::unordered_map<std::string, std::string>& logConfigInfoMap,
    std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap)
{
    for (auto& logInfo : logConfigInfoMap) {
        cJSON* jsonRoot = cJSON_Parse(logInfo.second.c_str());
        if (jsonRoot == nullptr) {
            HIVIEW_LOGW("no valid log info.");
            continue;
        }

        std::list<LogItemPtr> logItems = GetLogItemsFromJson(jsonRoot);

        std::vector<std::string> templates = GetLogTemplates(jsonRoot);
        if (!templates.empty()) {
            std::unordered_map<std::string, std::list<LogItemPtr>> templateWithLogItems;
            GetLogItemsByIndex(templates, templateWithLogItems);
            for (auto& items : templateWithLogItems) {
                logItems.insert(logItems.end(), items.second.begin(), items.second.end());
            }
        }

        logItemsMap.insert(std::make_pair(logInfo.first, logItems));
        cJSON_Delete(jsonRoot);
    }
}

void TarFileParser::AnalyseLogPathAttribute(LogPathAttributes& logPathAttributes, const cJSON* logItem)
{
    if (logItem == nullptr) {
        return;
    }
    std::string jsonValue;
    if (CJsonUtil::GetStringMemberValue(logItem, ITEM_KEY_PATH, jsonValue)) {
        logPathAttributes.logPathType = ABSOLUTE_FILE_LOG_PATH;
        logPathAttributes.fullPath.append(UnifyDirPath(jsonValue, false));
    } else if (CJsonUtil::GetStringMemberValue(logItem, ITEM_KEY_RUN, jsonValue)) {
        logPathAttributes.logPathType = CMD_LOG_PATH;
        logPathAttributes.cmdLine.append(jsonValue);
    } else if (CJsonUtil::GetStringMemberValue(logItem, ITEM_KEY_DIR, jsonValue)) {
        logPathAttributes.logPathType = DIR_PATTERN_LOG_PATH;
        logPathAttributes.dirPath.append(UnifyDirPath(jsonValue, true));
    } else {
        return;
    }
    if (CJsonUtil::GetStringMemberValue(logItem, ITEM_KEY_PATTERN, jsonValue)) {
        logPathAttributes.pattern.append(jsonValue);
    }
    if (CJsonUtil::GetStringMemberValue(logItem, ITEM_KEY_OPTION, jsonValue)) {
        ParsingOption(jsonValue, logPathAttributes);
    }
    if (CJsonUtil::GetStringMemberValue(logItem, ITEM_KEY_EXTRAKEY, jsonValue)) {
        logPathAttributes.extraKey.append(jsonValue);
    }
    if (CJsonUtil::GetStringMemberValue(logItem, ITEM_KEY_OUTPUT, jsonValue)) {
        logPathAttributes.output.append(jsonValue);
    }
    if (CJsonUtil::GetStringMemberValue(logItem, ITEM_KEY_PROTECT_TIME, jsonValue)) {
        logPathAttributes.protectTime = static_cast<int>(atoll(jsonValue.c_str()));
    }
    uint8_t jsonIntValue = 0;
    if (CJsonUtil::GetNumberMemberValue(logItem, ITEM_KEY_LEVEL, jsonIntValue)) {
        logPathAttributes.level = jsonIntValue;
    }
    if (CJsonUtil::GetNumberMemberValue(logItem, ITEM_KEY_PRIVACY, jsonIntValue)) {
        logPathAttributes.privacy = jsonIntValue;
    }
    int sleepTime = 0;
    if (CJsonUtil::GetNumberMemberValue(logItem, ITEM_SLEEP_TIME, sleepTime)) {
        logPathAttributes.sleepTime = sleepTime;
    }
}

void TarFileParser::InitSwitchAttributes(SwitchAttributes& switchAttributes)
{
    switchAttributes.switchType = UNKNOWN_SWITCH_TYPE;
    switchAttributes.switchPath.clear();
    switchAttributes.onValue.clear();
    switchAttributes.offValue.clear();
}

void TarFileParser::InitLogPathAttributes(LogPathAttributes& logPathAttributes)
{
    logPathAttributes.logPathType = UNKNOWN_LOG_PATH;
    logPathAttributes.latestNum = ULONG_MAX;
    logPathAttributes.maxSize = ULONG_MAX;
    logPathAttributes.protectTime = 0;
    logPathAttributes.dirPath.clear();
    logPathAttributes.pattern.clear();
    logPathAttributes.extraKey.clear();
    logPathAttributes.fullPath.clear();
    logPathAttributes.cmdLine.clear();
    logPathAttributes.output.clear();
    logPathAttributes.deleteFlag = false;
    logPathAttributes.cmdRelated = false;
    logPathAttributes.before = 0; // number of log files to be colleted before fault timestamp
    logPathAttributes.after = 0; // number of log files to be colleted after fault timestamp
    logPathAttributes.level = 0; // log faule level
    logPathAttributes.privacy = 0; // log privacy level
    logPathAttributes.sleepTime = 0;
    logPathAttributes.forwardTime = 0;
    logPathAttributes.backwardTime = 0;
}

LogItemPtr TarFileParser::ConvertToLogItem(const LogPathAttributes& logPathAttributes)
{
    if (userId_ < 0 && !EngineCommonUtils::GetCurrentUserId(userId_)) {
        HIVIEW_LOGW("Failed to obtain the user ID, use the default user ID.");
    }
    switch (logPathAttributes.logPathType) {
        case ABSOLUTE_FILE_LOG_PATH:
            return std::make_shared<AbsoluteLogItem>(logPathAttributes, userId_);
        case DIR_PATTERN_LOG_PATH:
            return std::make_shared<RegularMatchedLogItem>(logPathAttributes, userId_);
        case CMD_LOG_PATH:
            return std::make_shared<CommandLogItem>(logPathAttributes, userId_);
        default:
            break;
    }
    return nullptr;
}

void TarFileParser::ParsingOption(const std::string &optionValue, LogPathAttributes& logPathAttributes)
{
    if (optionValue.empty()) {
        return;
    }
    std::vector<std::string> optionList;
    StringUtil::SplitStr(optionValue, "|", optionList);
    for (auto& optionStr : optionList) {
        if (optionStr == "delete") {
            logPathAttributes.deleteFlag = true;
        } else if (optionStr == "cmdRelated") {
            logPathAttributes.cmdRelated = true;
        } else if (StringUtil::StartWith(optionStr, "latest=")) {
            uint64_t latestNum = GetTagNumberValue("latest=", optionValue);
            logPathAttributes.latestNum = latestNum;
        } else if (StringUtil::StartWith(optionStr, "maxsize=")) {
            uint64_t maxSize = GetTagNumberValue("maxsize=", optionValue);
            logPathAttributes.maxSize = maxSize * 1024; // 1024 is convert kb to bytes
        } else if (StringUtil::StartWith(optionStr, "fileNumber=")) {
            GetTagNumberRangeValue("fileNumber=", optionStr,
                logPathAttributes.before, logPathAttributes.after);
        } else if (StringUtil::StartWith(optionStr, "fileTime=")) {
            GetTagNumberRangeValue("fileTime=", optionStr,
                logPathAttributes.forwardTime, logPathAttributes.backwardTime);
        }
    }
}
}
