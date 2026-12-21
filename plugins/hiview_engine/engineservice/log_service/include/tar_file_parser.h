/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: tar file header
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

#ifndef TAR_FILE_PARSER_H
#define TAR_FILE_PARSER_H

#include <list>
#include <string>

#include "cJSON.h"
#include "log_item.h"

namespace OHOS::HiviewDFX {

enum SwitchType {
    UNKNOWN_SWITCH_TYPE = -1,
    PARAM_TYPE_SWITCH,
    NODE_TYPE_SWITCH
};

struct SwitchAttributes {
    SwitchType switchType = UNKNOWN_SWITCH_TYPE;
    std::string switchPath;
    std::string onValue;
    std::string offValue;
};

class TarFileParser {
public:
    TarFileParser(const std::string& indexFilePath, const std::string& tarFilePath,
        bool needCheckPrivacyLevel = true);
    ~TarFileParser() = default;
    void GetSwitchItemsByIndex(const std::vector<std::string>& index,
        std::unordered_map<std::string, std::list<SwitchAttributes>>& switchItemsMap);
    void GetLogItemsByIndex(const std::vector<std::string>& index,
        std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap);
    void GetMaxQuotaByIndex(const std::vector<std::string>& index,
        std::unordered_map<std::string, uint32_t>& maxQuotaMap);

private:
    void GetPosByKey(const std::vector<std::string>& key,
        std::unordered_map<std::string, std::pair<int, int>>& blockRangeMap);
    void GetFileInfoFromTar(std::unordered_map<std::string, std::pair<int, int>>& blockRangeMap,
        std::unordered_map<std::string, std::string>& logConfigInfoMap);
    void GetSwitchItems(std::unordered_map<std::string, std::string>& logConfigInfoMap,
        std::unordered_map<std::string, std::list<SwitchAttributes>>& switchItemsMap);
    void GetLogItems(const std::unordered_map<std::string, std::string>& logConfigInfoMap,
        std::unordered_map<std::string, std::list<LogItemPtr>>& logItemsMap);
    std::list<LogItemPtr> GetLogItemsFromJson(const cJSON* jsonRoot);
    void AnalyseLogPathAttribute(LogPathAttributes &logPathAttributes, const cJSON* logItem);
    void InitSwitchAttributes(SwitchAttributes& switchAttributes);
    void InitLogPathAttributes(LogPathAttributes& logPathAttributes);
    void ParsingOption(const std::string &optionValue, LogPathAttributes& logPathAttributes);
    LogItemPtr ConvertToLogItem(const LogPathAttributes& logPathAttributes);
    void GetLogConfigInfo(const std::vector<std::string>& index,
        std::unordered_map<std::string, std::string>& logConfigInfoMap);

private:
    std::string indexFilePath;
    std::string tarFilePath;
    bool needCheckPrivacyLevel;
    int userId_ = -1;
};
}
#endif
