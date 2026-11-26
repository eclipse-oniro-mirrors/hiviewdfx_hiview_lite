/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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

#ifndef LOG_FILE_MANAGER_H
#define LOG_FILE_MANAGER_H

#include "log_item.h"

#include <list>
#include <string>
#include <unordered_map>

#include "sys_event.h"
#include "tar_file_parser.h"

namespace OHOS::HiviewDFX {
enum LOG_BUSINESS_TYPE {
    LOG_BUSINESS_TYPE_UNKNOWN = -1,
    LOG_BUSINESS_TYPE_BETACLUB = 0,
    LOG_BUSINESS_TYPE_REMOTE_LOG,
    LOG_BUSINESS_TYPE_FAULT,
    LOG_BUSINESS_TYPE_PROTOCOL,
    LOG_BUSINESS_TYPE_EDM_LOG,
};

struct ConfigVersion {
    int32_t mainVersion {};
    int32_t subVersion {};
};

class LogFileManager {
public:
    LogFileManager(bool needCheckPrivacyLevel = true);
    ~LogFileManager();

    void GetLogPackList(LOG_BUSINESS_TYPE logBusinessType, const std::vector<std::string>& logIds,
        const std::unordered_map<std::string, std::string>& paramMap,
        std::unordered_map<std::string, std::list<LogPackUnit>>& logPackList,
        std::list<LogItemPtr>& cmdList);
    std::unordered_map<std::string, uint32_t> GetMaxQuota(LOG_BUSINESS_TYPE logBusinessType,
        const std::vector<std::string>& logIds) const;
    const std::string& GetMaintainFilePath() const;
    const std::string& GetConfigDir() const;
    bool GetSwitchList(const std::vector<uint32_t>& logIds,
        std::unordered_map<std::string, std::list<SwitchAttributes>>& switchItemsMap) const;
    void RecordMaintainInfo(const std::string& description, const std::vector<std::string>& content) const;
    void DeleteFiles(const std::list<LogPackUnit>& logPackList);
    void DeleteFiles(const std::unordered_map<std::string, std::list<LogPackUnit>>& logPackList);
    void DeleteMaintain();
    void FilterLogFileList(std::unordered_map<std::string, std::list<LogPackUnit>>& logPackList);
    void FilterLogFileList(std::list<LogPackUnit>& logPackList);
    void GetLogItems(LOG_BUSINESS_TYPE type, const std::string& domain,
        const std::string& eventName, std::list<LogItemPtr>& logItems) const;
    void GetFaultLogListFromItems(const std::list<LogItemPtr>& logItems,
        const std::unordered_map<std::string, std::string>& paramMap, std::list<LogPackUnit>& logPackList);

private:
    void GetLogListFromItems(const std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap,
        const std::unordered_map<std::string, std::string>& paramMap,
        std::unordered_map<std::string, std::list<LogPackUnit>>& logPackList) const;
    void GetLogItems(LOG_BUSINESS_TYPE type, const std::vector<std::string>& logIds,
        std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap) const;
    std::string GetLogFileNameByType(LOG_BUSINESS_TYPE type) const;
    std::string GetIndexFileNameByType(LOG_BUSINESS_TYPE type) const;
    void RenameDestFile(LogPackUnit& log);
    ConfigVersion GetConfigVersion(const std::string &versionFile);
    void InitConfigPath();
    void ExtractCmdItem(std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap,
        const std::unordered_map<std::string, std::string>& paramMap, std::list<LogItemPtr>& cmdList);

private:
    std::unordered_set<std::string> existSrcLogPathSet_;
    std::unordered_set<std::string> existDestLogPathSet_;
    std::string maintainFilePath_;
    std::string configPath_;
    bool needCheckPrivacyLevel_;
};
}
#endif
