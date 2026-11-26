/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
 * Description: manage log files
 * Author: zongquan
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

#include "log_file_manager.h"

#include <fstream>
#include <sys/stat.h>
#include <unordered_set>

#include "engine_common_utils.h"
#include "engine_utils.h"
#include "file_util.h"
#include "hiview_logger.h"
#include "parameter_ex.h"
#include "string_util.h"
#include "tar_file_parser.h"
#include "zip_util.h"

namespace OHOS::HiviewDFX {
DEFINE_LOG_TAG("LogFileManager");
namespace {
const std::string SYSTEM_ETC_DIR_NAME = "/system/etc/hiview/";
const std::string DATA_SYSTEM_DIR_NAME = "/data/system/hiview/";
constexpr char BETACLUB_LOG_FILE_NAME[] = "betaclub.tar";
constexpr char BETACLUB_INDEX_FILE_NAME[] = "betaclub.json";
constexpr char FAULT_LOG_FILE_NAME[] = "fault.tar";
constexpr char FAULT_INDEX_FILE_NAME[] = "fault.json";
constexpr char REMOTE_LOG_FILE_NAME[] = "remotelog.tar";
constexpr char REMOTE_INDEX_FILE_NAME[] = "remotelog.json";
constexpr char PROTOCOL_LOG_FILE_NAME[] = "protocol.tar";
constexpr char PROTOCOL_INDEX_FILE_NAME[] = "protocol.json";
};

LogFileManager::~LogFileManager()
{
    if (!FileUtil::RemoveFile(maintainFilePath_)) {
        HIVIEW_LOGI("remove fail : %{public}s", maintainFilePath_.c_str());
    }
}

LogFileManager::LogFileManager(bool needCheckPrivacyLevel)
{
    std::string maintainFileDir  = EngineUtils::GetLogPackTempDir() + "log/";
    if (!FileUtil::FileExists(maintainFileDir) &&
        !FileUtil::ForceCreateDirectory(maintainFileDir, FileUtil::FILE_PERM_770)) {
        HIVIEW_LOGE("create maintaince info dir: %{public}s failed.", maintainFileDir.c_str());
    }
    maintainFilePath_ = maintainFileDir + "maintain_info_" + std::to_string(rand()) + ".txt";
    InitConfigPath();
    needCheckPrivacyLevel_ = needCheckPrivacyLevel;
}

const std::string& LogFileManager::GetMaintainFilePath() const
{
    return maintainFilePath_;
}

const std::string& LogFileManager::GetConfigDir() const
{
    return configPath_;
}

ConfigVersion LogFileManager::GetConfigVersion(const std::string& versionFile)
{
    std::string versionStr;
    FileUtil::LoadStringFromFile(versionFile, versionStr);
    std::vector<std::string> versionVec;
    StringUtil::SplitStr(versionStr, ".", versionVec);
    ConfigVersion version;
    const int versionSize = 2; // mainVersion and subVerison in config file
    if (versionVec.size() != versionSize) {
        return version;
    }
    version.mainVersion = StringUtil::StrToInt(versionVec[0]);
    version.subVersion =  StringUtil::StrToInt(versionVec[1]);
    return version;
}

void LogFileManager::InitConfigPath()
{
    std::string localVersionFile = SYSTEM_ETC_DIR_NAME + "/" + "hiview_config_version";
    auto localVersion = GetConfigVersion(localVersionFile);
    std::string cloudVersionFile = DATA_SYSTEM_DIR_NAME + "/" + "hiview_config_version";
    auto cloudVersion = GetConfigVersion(cloudVersionFile);
    if (cloudVersion.mainVersion == 0 || localVersion.mainVersion == 0) {
        configPath_ = SYSTEM_ETC_DIR_NAME;
        return;
    }
    if (cloudVersion.mainVersion > localVersion.mainVersion ||
    (cloudVersion.mainVersion == localVersion.mainVersion && cloudVersion.subVersion > localVersion.subVersion)) {
        configPath_ = DATA_SYSTEM_DIR_NAME;
        return;
    }
    configPath_ = SYSTEM_ETC_DIR_NAME;
}

bool LogFileManager::GetSwitchList(const std::vector<uint32_t>& logIds,
    std::unordered_map<std::string, std::list<SwitchAttributes>>& switchItemsMap) const
{
    std::string indexFilePath = GetIndexFileNameByType(LOG_BUSINESS_TYPE_REMOTE_LOG);
    std::string tarFilePath = GetLogFileNameByType(LOG_BUSINESS_TYPE_REMOTE_LOG);
    if (indexFilePath.empty() || tarFilePath.empty()) {
        HIVIEW_LOGE("no matched file");
        return false;
    }
    indexFilePath.insert(0, configPath_);
    tarFilePath.insert(0, configPath_);
    TarFileParser tarFileParser(indexFilePath, tarFilePath);
    std::vector<std::string> logIdsStr;
    std::for_each(logIds.cbegin(), logIds.cend(),
        [&logIdsStr](const uint32_t& logId) {
        logIdsStr.push_back(std::to_string(logId));
    });
    tarFileParser.GetSwitchItemsByIndex(logIdsStr, switchItemsMap);
    return true;
}

void LogFileManager::GetLogItems(LOG_BUSINESS_TYPE type, const std::vector<std::string>& logIds,
    std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap) const
{
    std::string indexFilePath = GetIndexFileNameByType(type);
    std::string tarFilePath = GetLogFileNameByType(type);
    if (indexFilePath.empty() || tarFilePath.empty()) {
        HIVIEW_LOGE("no matched file, type: %{public}d", type);
        return;
    }
    indexFilePath.insert(0, configPath_);
    tarFilePath.insert(0, configPath_);
    TarFileParser tarFileParser(indexFilePath, tarFilePath, needCheckPrivacyLevel_);
    tarFileParser.GetLogItemsByIndex(logIds, logItemsMap);
}

void LogFileManager::GetLogItems(LOG_BUSINESS_TYPE type,
    const std::string& domain, const std::string& eventName, std::list<LogItemPtr>& logItems) const
{
    std::string indexFilePath = GetIndexFileNameByType(type);
    std::string tarFilePath = GetLogFileNameByType(type);
    if (indexFilePath.empty() || tarFilePath.empty()) {
        HIVIEW_LOGE("no matched file, type: %{public}d, domain: %{public}s, eventName: %{public}s.",
            type, domain.c_str(), eventName.c_str());
        return;
    }
    indexFilePath.insert(0, configPath_);
    tarFilePath.insert(0, configPath_);
    std::string index;
    index.append(domain).append("/").append(eventName);
    TarFileParser tarFileParser(indexFilePath, tarFilePath, needCheckPrivacyLevel_);
    std::unordered_map<std::string, std::list<LogItemPtr>> logItemsMap;
    tarFileParser.GetLogItemsByIndex({index}, logItemsMap);
    for (auto& logItem : logItemsMap) {
        logItems.insert(logItems.end(), logItem.second.begin(), logItem.second.end());
    }
}

std::string LogFileManager::GetLogFileNameByType(LOG_BUSINESS_TYPE type) const
{
    switch (type) {
        case LOG_BUSINESS_TYPE_BETACLUB:
            return std::string(BETACLUB_LOG_FILE_NAME);
        case LOG_BUSINESS_TYPE_REMOTE_LOG:
            return std::string(REMOTE_LOG_FILE_NAME);
        case LOG_BUSINESS_TYPE_FAULT:
            return std::string(FAULT_LOG_FILE_NAME);
        case LOG_BUSINESS_TYPE_PROTOCOL:
            return std::string(PROTOCOL_LOG_FILE_NAME);
        case LOG_BUSINESS_TYPE_EDM_LOG:
            return std::string(REMOTE_LOG_FILE_NAME);
        default:
            return std::string();
    }
}

std::string LogFileManager::GetIndexFileNameByType(LOG_BUSINESS_TYPE type) const
{
    switch (type) {
        case LOG_BUSINESS_TYPE_BETACLUB:
            return std::string(BETACLUB_INDEX_FILE_NAME);
        case LOG_BUSINESS_TYPE_REMOTE_LOG:
            return std::string(REMOTE_INDEX_FILE_NAME);
        case LOG_BUSINESS_TYPE_FAULT:
            return std::string(FAULT_INDEX_FILE_NAME);
        case LOG_BUSINESS_TYPE_PROTOCOL:
            return std::string(PROTOCOL_INDEX_FILE_NAME);
        case LOG_BUSINESS_TYPE_EDM_LOG:
            return std::string(REMOTE_INDEX_FILE_NAME);
        default:
            return std::string();
    }
}

void LogFileManager::ExtractCmdItem(std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap,
    const std::unordered_map<std::string, std::string>& paramMap, std::list<LogItemPtr>& cmdList)
{
    std::string dropFileReason;
    std::vector<std::string> allDropCmdReason;
    std::set<size_t> logItemRecords;
    for (auto itemsIter = logItemsMap.begin(); itemsIter != logItemsMap.end(); ++itemsIter) {
        std::unordered_map<std::string, std::string> params;
        EngineUtils::SplitParams(paramMap.at(itemsIter->first), params);
        for (auto itr = itemsIter->second.begin() ; itr != itemsIter->second.end();) {
            if (*itr == nullptr) {
                ++itr;
                continue;
            }
            if (!(*itr)->CheckExtra(params, dropFileReason)) {
                allDropCmdReason.emplace_back(dropFileReason);
                dropFileReason.clear();
                itr = itemsIter->second.erase(itr);
                continue;
            }
            size_t itemHash = (*itr)->GetHash();
            if (logItemRecords.find(itemHash) != logItemRecords.end()) {
                itr = itemsIter->second.erase(itr);
                continue;
            }
            logItemRecords.insert(itemHash);
            if ((*itr)->GetPathType() == CMD_LOG_PATH || (*itr)->IsCmdRelated()) {
                cmdList.push_back(*itr);
                itr = itemsIter->second.erase(itr);
                continue;
            }
            ++itr;
        }
    }
    RecordMaintainInfo("dropped cmd :", allDropCmdReason);
}

void LogFileManager::GetLogPackList(LOG_BUSINESS_TYPE logBusinessType, const std::vector<std::string>& logIds,
    const std::unordered_map<std::string, std::string>& paramMap,
    std::unordered_map<std::string, std::list<LogPackUnit>>& logPackList,
    std::list<LogItemPtr>& cmdList)
{
    std::unordered_map<std::string, std::list<LogItemPtr>> logItemsMap;
    GetLogItems(logBusinessType, logIds, logItemsMap);
    if (logBusinessType == LOG_BUSINESS_TYPE_BETACLUB) {
        ExtractCmdItem(logItemsMap, paramMap, cmdList);
    }
    GetLogListFromItems(logItemsMap, paramMap, logPackList);
}

void LogFileManager::GetFaultLogListFromItems(
    const std::list<LogItemPtr>& logItems, const std::unordered_map<std::string, std::string>& paramMap,
    std::list<LogPackUnit>& logPackList)
{
    std::string dropFileReason;
    std::vector<std::string> allDropFileReason;
    for (auto& logItemPtr : logItems) {
        if (logItemPtr->CheckExtra(paramMap, dropFileReason)) {
            logItemPtr->CollectLogFile(logPackList, dropFileReason);
        }
        if (!dropFileReason.empty()) {
            allDropFileReason.emplace_back(dropFileReason);
            dropFileReason.clear();
        }
    }
    bool IsFactoryMode = Parameter::IsFactoryMode();
    std::vector<std::string> packFileVector;
    for (auto iter = logPackList.begin(); iter != logPackList.end();) {
        if (!IsFactoryMode && (iter->logSrcPath_.find("/data/log/hilog/hilog.") == 0 ||
            iter->logSrcPath_.find("/data/log/hilog/hilog_kmsg") == 0)) {
            iter = logPackList.erase(iter);
            continue;
        }
        packFileVector.emplace_back(iter->logSrcPath_);
        ++iter;
    }
    // Record maintain info, and add maintain to pack-log list and drop-log list
    RecordMaintainInfo("catched files :", packFileVector);
    RecordMaintainInfo("dropped files :", allDropFileReason);
}

void LogFileManager::GetLogListFromItems(const std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap,
    const std::unordered_map<std::string, std::string>& paramMap,
    std::unordered_map<std::string, std::list<LogPackUnit>>& logPackList) const
{
    for (auto& idlogItems : logItemsMap) {
        std::string dropFileReason;
        std::vector<std::string> allDropFileReason;
        std::list<LogPackUnit> packFilePairList;
        std::unordered_map<std::string, std::string> params;
        EngineUtils::SplitParams(paramMap.at(idlogItems.first), params);
        for (auto& logItemPtr : idlogItems.second) {
            if (!logItemPtr->CheckExtra(params, dropFileReason)) {
                allDropFileReason.emplace_back(dropFileReason);
                dropFileReason.clear();
                continue;
            }
            logItemPtr->CollectLogFile(packFilePairList, dropFileReason);
            if (!dropFileReason.empty()) {
                allDropFileReason.emplace_back(dropFileReason);
                dropFileReason.clear();
            }
        }

        std::vector<std::string> packFileVector;
        std::list<LogPackUnit> packFileList;
        for (auto& filePair : packFilePairList) {
            packFileVector.emplace_back(filePair.logSrcPath_);
            packFileList.emplace_back(filePair);
        }

        logPackList.insert(std::make_pair(idlogItems.first, packFileList));
        packFileList.clear();

        RecordMaintainInfo("log id :", {idlogItems.first});
        RecordMaintainInfo("catched files :", packFileVector);
        RecordMaintainInfo("dropped files :", allDropFileReason);
    }
}

void LogFileManager::FilterLogFileList(std::list<LogPackUnit>& logPackList)
{
    for (auto& file : logPackList) {
        file.logDestPath_ = file.logDestPath_.empty() ?
            ZipUtil::GetDestFilePath(file.logSrcPath_, "", KEEP_ONE_PARENT_PATH) : file.logDestPath_;
        if (existSrcLogPathSet_.count(file.logSrcPath_) == 0 && existDestLogPathSet_.count(file.logDestPath_) > 0) {
            // same dest path, but different src path, rename dest path.
            RenameDestFile(file);
        }
        existSrcLogPathSet_.insert(file.logSrcPath_);
        existDestLogPathSet_.insert(file.logDestPath_);
    }
}

void LogFileManager::FilterLogFileList(std::unordered_map<std::string, std::list<LogPackUnit>>& logPackList)
{
    for (auto& idFileListPair : logPackList) {
        FilterLogFileList(idFileListPair.second);
    }
}

void LogFileManager::RenameDestFile(LogPackUnit& log)
{
    std::string newLogName;
    std::vector<std::string> splitResult;
    StringUtil::SplitStr(log.logSrcPath_, "/", splitResult);
    for (size_t i = 0; i < splitResult.size(); ++i) {
        newLogName.append(splitResult[i]);
        if (i != splitResult.size() - 1) {
            newLogName.append("_");
        }
    }
    std::string directory = FileUtil::ExtractFilePath(log.logDestPath_);
    std::string newLogPath = directory + newLogName;
    log.logDestPath_ = newLogPath;
}

std::unordered_map<std::string, uint32_t> LogFileManager::GetMaxQuota(LOG_BUSINESS_TYPE logBusinessType,
    const std::vector<std::string>& logIds) const
{
    std::string indexFilePath = GetIndexFileNameByType(logBusinessType);
    std::string tarFilePath = GetLogFileNameByType(logBusinessType);
    std::unordered_map<std::string, uint32_t> maxQuotaMap;
    if (indexFilePath.empty() || tarFilePath.empty()) {
        HIVIEW_LOGE("no matched file");
        return maxQuotaMap;
    }
    indexFilePath.insert(0, configPath_);
    tarFilePath.insert(0, configPath_);
    TarFileParser tarFileParser(indexFilePath, tarFilePath);
    tarFileParser.GetMaxQuotaByIndex(logIds, maxQuotaMap);
    return maxQuotaMap;
}

void LogFileManager::DeleteFiles(const std::list<LogPackUnit>& logPackList)
{
    for (auto& file : logPackList) {
        if (!file.isDelete_) {
            continue;
        }
        if (remove(file.logSrcPath_.c_str()) != 0 && errno != ENOENT) { // ENOENT: No such file or directory
            HIVIEW_LOGI("remove fail : %{public}s",
                StringUtil::HideStrInfo(FileUtil::ExtractFileName(file.logSrcPath_)).c_str());
        }
    }
}

void LogFileManager::DeleteFiles(const std::unordered_map<std::string, std::list<LogPackUnit>>& logPackList)
{
    for (auto& filePair : logPackList) {
        DeleteFiles(filePair.second);
    }
}

void LogFileManager::RecordMaintainInfo(const std::string& description, const std::vector<std::string>& content) const
{
    std::ofstream maintainFileStream;
    maintainFileStream.open(maintainFilePath_, std::ios::app);
    if (!maintainFileStream.is_open()) {
        HIVIEW_LOGW("create maintain file failed.");
        return;
    }

    maintainFileStream << description << std::endl;
    for (auto& record : content) {
        maintainFileStream << record << std::endl;
    }
    maintainFileStream.close();
}
}
