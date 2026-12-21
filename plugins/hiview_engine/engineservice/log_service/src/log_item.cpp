/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: log item classes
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

#include "log_item.h"

#include <chrono>
#include <cinttypes>
#include <cstdlib>
#include <thread>
#include <unordered_map>
#include <unordered_set>

#include "command_executor.h"
#include "engine_utils.h"
#include "file_util.h"
#include "hiview_logger.h"
#include "string_util.h"

namespace OHOS::HiviewDFX {
DEFINE_LOG_TAG("HIVIEW_LOG_ITEM");
namespace {
constexpr char KEY_USER_ID[] = "__USER_ID__";
constexpr int COLLECT_LOG_FILE_ERROR = -1;
constexpr int COLLECT_LOG_FILE_SUCCESS = 0;
constexpr int SPLIT_PARAMS_NUMBER = 2;
constexpr int FUNCTION_TYPE_SUFFIX_INDEX = 1;
constexpr int MAX_SLEEP_TIME = 5000; // 5s
constexpr uint8_t MINUTES_TO_SECONDS = 60;
const std::unordered_set<std::string> VALID_COMMAND = {"hidumper", "cat", "sleep", "hilog"};
constexpr int32_t SECONDS_PER_WEEK = 60 * 60 * 24 * 7; // 7 days
constexpr int16_t MAX_HILOG_FILE_NUM = 1000;

size_t GetIndexByTime(const std::vector<PairTimeFile>& fileList, time_t time)
{
    const size_t fileNumber = fileList.size();
    for (size_t pos = 0; pos < fileNumber; ++pos) {
        if (fileList[pos].time.tv_sec <= time) {
            return pos;
        }
    }
    return fileNumber;
}

void SortByFileId(std::vector<PairTimeFile>& fileList)
{
    sort(fileList.begin(), fileList.end(), [](const PairTimeFile& left, const PairTimeFile& right) {
        return left.fileId < right.fileId;
    });
}

uint32_t GetIndexByFileId(const std::vector<PairTimeFile>& fileList, int16_t latestFileId)
{
    for (auto iter = fileList.cbegin(); iter != fileList.cend(); ++iter) {
        if (iter->fileId == latestFileId) {
            return iter - fileList.cbegin();
        }
    }
    return 0;
}

bool CheckFileId(int16_t fileId, int16_t start, int16_t end)
{
    // hilog fileId in [0, 999]
    if (start < 0) {
        return fileId >= start + MAX_HILOG_FILE_NUM || fileId <= end;
    }
    if (end >= MAX_HILOG_FILE_NUM) {
        return fileId >= start || fileId <= end - MAX_HILOG_FILE_NUM;
    }
    return fileId >= start && fileId <= end;
}
}

inline void RecordUncapturedLog(std::string& recordBuffer, const std::string& filePath, const std::string& reason)
{
    recordBuffer.append("FilePath: ").append(filePath).append("; Reason: ").append(reason);
}

inline bool IsExpressionMatched(const std::string& key, const std::string& value, const std::regex& regexExpression)
{
    std::string matchedStr;
    matchedStr.append(key).append(":").append(value);
    return regex_match(matchedStr, regexExpression);
}

bool IsPackageNameMatched(const std::string& packageNames, const std::regex& regexExpression)
{
    if (packageNames.empty()) {
        return false;
    }
    std::vector<std::string> packageNameList;
    OHOS::HiviewDFX::StringUtil::SplitStr(packageNames, ",", packageNameList); // package names joined by ','
    for (auto& packageName : packageNameList) {
        if (IsExpressionMatched("PACKAGENAME", packageName, regexExpression)) {
            return true;
        }
    }
    return false;
}

std::string GetFormatTimeByType(const std::string& timeStr, const std::string& type)
{
    if (type == "LST") {
        return EngineUtils::GetFormatTime(timeStr, false, false);
    } else if (type == "LMST") {
        return EngineUtils::GetFormatTime(timeStr, false, true);
    } else if (type == "UTC") {
        return EngineUtils::GetFormatTime(timeStr, true, false);
    }
    HIVIEW_LOGW("invalid type: %{public}s", type.c_str());
    return "";
}

static bool CheckAndGetResult(const std::unordered_map<std::string, std::string>& paramMap,
    const std::string& keyWord, std::string& result)
{
    if (keyWord.empty()) {
        return false;
    }
    if (keyWord.find(':') != std::string::npos) {
        std::vector<std::string> splitParam;
        StringUtil::SplitStr(keyWord, ":", splitParam);
        if (splitParam.size() != SPLIT_PARAMS_NUMBER || paramMap.find(splitParam[0]) == paramMap.end()) {
            HIVIEW_LOGW("incorrect number of ':' or keyword not exist: %{public}s", keyWord.c_str());
            return false;
        }
        std::string timeStr = GetFormatTimeByType(paramMap.at(splitParam[0]), splitParam[FUNCTION_TYPE_SUFFIX_INDEX]);
        if (timeStr.empty()) {
            HIVIEW_LOGW("convert time failed, keyWord:%{public}s", keyWord.c_str());
            return false;
        }
        result = StringUtil::ReplaceStr(result, "#{" + keyWord + "}", timeStr);
    } else {
        if (paramMap.find(keyWord) == paramMap.end()) {
            HIVIEW_LOGW("keyword not exist: %{public}s", keyWord.c_str());
            return false;
        }
        if (paramMap.at(keyWord).find("..") != std::string::npos) {
            HIVIEW_LOGW("paramMap include illegal content: %{public}s", paramMap.at(keyWord).c_str());
            return false;
        }
        result = StringUtil::ReplaceStr(result, "#{" + keyWord + "}", paramMap.at(keyWord));
    }
    return true;
}

static std::string CheckAndReplacePlaceHolder(
    const std::string& srcStr, const std::unordered_map<std::string, std::string>& paramMap)
{
    std::string result(srcStr);
    size_t startIndex = 0;
    size_t endIndex = 0;
    int placeHolderNum = 0;
    bool isValid = false;
    do {
        startIndex = srcStr.find("#{", startIndex);
        if (startIndex == std::string::npos) {
            isValid = true;
            break;
        }
        startIndex += 2; // 2, increase start index for keyword extract
        endIndex = srcStr.find("}", startIndex);
        if (endIndex == std::string::npos) {
            HIVIEW_LOGW("end index invalid.");
            break;
        }
        std::string keyWord = srcStr.substr(startIndex, endIndex - startIndex);
        if (!CheckAndGetResult(paramMap, keyWord, result)) {
            HIVIEW_LOGW("keyword not exist: %{public}s", keyWord.c_str());
            break;
        }
        startIndex = endIndex + 1; // increase start index
        ++placeHolderNum;
    } while (true);
    HIVIEW_LOGD("num of place holder: %{public}d", placeHolderNum);
    return isValid ? result : "";
}

bool IsMatchExtraKey(const std::unordered_map<std::string, std::string>& paramMap, const std::string& extraKey)
{
    if (extraKey.empty()) {
        return true;
    }
    if (paramMap.empty()) {
        return false;
    }
    std::regex regexExpression(extraKey);
    for (auto iter = paramMap.cbegin(); iter !=paramMap.cend(); ++iter) {
        if (iter->first == "PACKAGENAME") {
            if (IsPackageNameMatched(iter->second, regexExpression)) {
                return true;
            }
        } else {
            if (IsExpressionMatched(iter->first, iter->second, regexExpression)) {
                return true;
            }
        }
    }
    return false;
}

size_t LogItem::GetHash()
{
    return std::hash<std::string>{}(GetString());
}

LogPathType LogItem::GetPathType()
{
    return type_;
}

bool LogItem::IsCmdRelated()
{
    return cmdRelated_;
}

std::string LogItem::CheckAndReplaceValue(
    const std::string& srcStr, const std::unordered_map<std::string, std::string>& paramMap)
{
    std::string result = CheckAndReplacePlaceHolder(srcStr, paramMap);
    return StringUtil::ReplaceStr(result, KEY_USER_ID, std::to_string(userId_));
}

bool AbsoluteLogItem::CheckExtra(const std::unordered_map<std::string, std::string>& paramMap,
    std::string& dropFileReason)
{
    if (filePath.empty()) {
        HIVIEW_LOGE("asolute file is empty.");
        return false;
    }
    if (!IsMatchExtraKey(paramMap, extraKey)) {
        RecordUncapturedLog(dropFileReason, filePath, "the extra key is not matched.");
        return false;
    }
    replacedPath = CheckAndReplaceValue(filePath, paramMap);
    if (replacedPath.empty()) {
        RecordUncapturedLog(dropFileReason, filePath, "no invalid params.");
        return false;
    }
    return true;
}

int AbsoluteLogItem::CollectLogFile(std::list<LogPackUnit>& packFileList, std::string& dropFileReason)
{
    if (FileUtil::FileExists(replacedPath)) {
        char realPath[PATH_MAX] = {0};
        if (realpath(replacedPath.c_str(), realPath) == nullptr) {
            packFileList.emplace_back(LogPackUnit(replacedPath, isDeleteAfterPackage));
        } else {
            packFileList.emplace_back(LogPackUnit(realPath, isDeleteAfterPackage));
        }
    } else {
        RecordUncapturedLog(dropFileReason, replacedPath, "the file is not exist.");
    }
    return 0;
}

std::string AbsoluteLogItem::GetString()
{
    std::string str = std::to_string(static_cast<int>(type_)).
        append(replacedPath).append(isDeleteAfterPackage ? "true" : "false");
    return str;
}

bool RegularMatchedLogItem::CheckExtra(const std::unordered_map<std::string, std::string>& paramMap,
    std::string& dropFileReason)
{
    if (directory.empty() || pattern.empty()) {
        HIVIEW_LOGE("dir:%{public}s or pattern:%{public}s is empty", directory.c_str(), pattern.c_str());
        return false;
    }
    if (!IsMatchExtraKey(paramMap, extraKey)) {
        RecordUncapturedLog(dropFileReason, directory + pattern, "the extra key is not matched.");
        return false;
    }
    replacedDir = CheckAndReplaceValue(directory, paramMap);
    if (replacedDir.empty()) {
        RecordUncapturedLog(dropFileReason, directory + pattern, "invalid replacement for dir.");
        return false;
    }
    replacedPattern = CheckAndReplaceValue(pattern, paramMap);
    if (replacedPattern.empty()) {
        RecordUncapturedLog(dropFileReason, replacedDir + pattern, "invalid replacement for pattern.");
        return false;
    }
    ParseFaultTime(paramMap);
    return true;
}

int RegularMatchedLogItem::CollectLogFile(std::list<LogPackUnit>& packFileList, std::string& dropFileReason)
{
    std::vector<PairTimeFile> fileList;
    DirectoryFileSearch directoryFileSearch;
    directoryFileSearch.GetFileList(replacedDir, replacedPattern, fileList);
    return CollectLogFileFromList(fileList, packFileList, dropFileReason);
}

int RegularMatchedLogItem::CollectLogFileFromList(std::vector<PairTimeFile>& fileList,
    std::list<LogPackUnit>& packFileList, std::string& dropFileReason)
{
    if (fileList.empty()) {
        RecordUncapturedLog(dropFileReason, replacedDir + replacedPattern, "the folder is empty.");
        return 0;
    }
    if (faultTime > 0) {
        if (afterFaultTimeFileNum > 0 && beforeFaultTimeFileNum > 0) {
            return CollectFileBasedOnFaultTime(packFileList, fileList, dropFileReason);
        }
        if (forwardTime > 0 || backwardTime > 0) {
            const time_t minTime = faultTime - forwardTime * MINUTES_TO_SECONDS;
            const time_t maxTime = faultTime + backwardTime * MINUTES_TO_SECONDS;
            uint16_t collectedFileNum = CollectFileByTimeRange(
                packFileList, fileList, minTime, maxTime, dropFileReason);
            // if cannot get file by time range, then try to get file by latest file number
            if (collectedFileNum > 0 || latestFileNum == ULONG_MAX) {
                return 0;
            }
            HIVIEW_LOGI("cannot get file by time range, try to get file by latest number.");
        }
    }
    return CollectLatestFile(packFileList, fileList, dropFileReason);
}

std::string RegularMatchedLogItem::GetString()
{
    std::string str = std::to_string(static_cast<int>(type_)).append(replacedDir).
        append(replacedPattern).append(std::to_string(latestFileNum)).
        append(std::to_string(singleFileMaxSize)).append(std::to_string(beforeFaultTimeFileNum)).
        append(std::to_string(afterFaultTimeFileNum)).append(isDeleteAfterPackage ? "true" : "false");
    return str;
}

bool RegularMatchedLogItem::CollectSingleLogFile(const PairTimeFile& fileInfo,
    std::list<LogPackUnit>& packFileList, std::string& dropFileReason)
{
    uint64_t fileSize = FileUtil::GetFileSize(fileInfo.fullPath);
    if (fileSize <= singleFileMaxSize) {
        packFileList.emplace_back(LogPackUnit(fileInfo.fullPath, isDeleteAfterPackage, fileInfo.destPathInZip));
        return true;
    }
    RecordUncapturedLog(dropFileReason, fileInfo.fullPath,
        "the size " + std::to_string(fileSize) + " exceeds " + std::to_string(singleFileMaxSize) + ".");
    return false;
}

int RegularMatchedLogItem::CollectFileBasedOnFaultTime(std::list<LogPackUnit>& packFileList,
    std::vector<PairTimeFile>& fileList, std::string& dropFileReason)
{
    if (IsHilogFile()) {
        CollectHilogFileBasedOnFaultTime(packFileList, fileList, dropFileReason);
        return 0;
    }
    DirectoryFileSearch directoryFileSearch;
    uint32_t index = directoryFileSearch.GetIndexOfLatestFileBeforeTime(fileList, faultTime);
    uint32_t fileCount = 0;
    for (auto iter = fileList.cbegin() + index; iter != fileList.cend() &&
        fileCount < beforeFaultTimeFileNum; ++iter) {
        if (CollectSingleLogFile(*iter, packFileList, dropFileReason)) {
            ++fileCount;
        }
    }
    if (index == 0) {
        return 0;
    }
    fileCount = 0;
    for (auto iter = fileList.cbegin() + index - 1; iter >= fileList.cbegin() &&
        fileCount < afterFaultTimeFileNum; --iter) {
        if (CollectSingleLogFile(*iter, packFileList, dropFileReason)) {
            ++fileCount;
        }
    }
    return 0;
}

uint16_t RegularMatchedLogItem::CollectFileByTimeRange(std::list<LogPackUnit>& packFileList,
    const std::vector<PairTimeFile>& fileList, time_t minTime, time_t maxTime, std::string& dropFileReason)
{
    size_t index = GetIndexByTime(fileList, faultTime);
    // collect file number cannot exceed latest number if it exists
    uint16_t maxCount = static_cast<uint16_t>(latestFileNum > 0 ? latestFileNum : fileList.size());
    uint16_t collectedFileNum = 0;
    // files before the special time point are preferentially collected
    for (auto pos = index; pos < fileList.size(); ++pos) {
        if (collectedFileNum >= maxCount || fileList[pos].time.tv_sec < minTime) {
            break;
        }
        if (CollectSingleLogFile(fileList[pos], packFileList, dropFileReason)) {
            ++collectedFileNum;
        }
    }
    if (index == 0) {
        return collectedFileNum;
    }
    size_t pos = index;
    do {
        --pos;
        if (collectedFileNum >= maxCount || fileList[pos].time.tv_sec > maxTime) {
            break;
        }
        if (CollectSingleLogFile(fileList[pos], packFileList, dropFileReason)) {
            ++collectedFileNum;
        }
    } while (pos > 0);
    return collectedFileNum;
}

int RegularMatchedLogItem::CollectLatestFile(std::list<LogPackUnit>& packFileList,
    std::vector<PairTimeFile>& fileList, std::string& dropFileReason)
{
    if (IsHilogFile()) {
        CollectLatestHilogFile(packFileList, fileList, dropFileReason);
        return 0;
    }
    uint64_t fileCount = 0;
    for (auto iter = fileList.cbegin(); iter != fileList.cend() && fileCount < latestFileNum; ++iter) {
        if (CollectSingleLogFile(*iter, packFileList, dropFileReason)) {
            ++fileCount;
        }
    }
    return 0;
}

void RegularMatchedLogItem::ParseFaultTime(const std::unordered_map<std::string, std::string>& paramMap)
{
    for (auto iter = paramMap.cbegin(); iter !=paramMap.cend(); ++iter) {
        if (iter->first == "faultTime") {
            faultTime = static_cast<time_t>(atoll(iter->second.c_str()));
            return;
        }
    }
}

bool RegularMatchedLogItem::IsHilogFile()
{
    return FileUtil::IncludeTrailingPathDelimiter(replacedDir) == "/data/log/hilog/" &&
        (replacedPattern.find("hilog.") == 0 || replacedPattern.find("hilog_kmsg.") == 0);
}

void RegularMatchedLogItem::CollectHilogFileBasedOnFaultTime(std::list<LogPackUnit>& packFileList,
    std::vector<PairTimeFile>& fileList, std::string& dropFileReason)
{
    DirectoryFileSearch directoryFileSearch;
    uint32_t index = directoryFileSearch.GetIndexOfLatestFileBeforeTime(fileList, faultTime);
    CollectFileInfo collectFileInfo;
    collectFileInfo.faultTime = faultTime;
    if (index == fileList.size()) {
        index = fileList.size() - 1; // closest after faultTime
        collectFileInfo.isBeforeFaultTime = false;
    }
    int16_t latestFileId = fileList[index].fileId; // closest to faultTime
    // collect hilog file by file id
    SortByFileId(fileList);
    uint32_t latestIndex = GetIndexByFileId(fileList, latestFileId);
    collectFileInfo.latestIndex = latestIndex;

    collectFileInfo.fileNum = beforeFaultTimeFileNum;
    CollectBeforeLatestFileId(packFileList, fileList, collectFileInfo, dropFileReason);

    collectFileInfo.fileNum = afterFaultTimeFileNum;
    CollectAfterLatestFileId(packFileList, fileList, collectFileInfo, dropFileReason);
}

void RegularMatchedLogItem::CollectLatestHilogFile(std::list<LogPackUnit>& packFileList,
    std::vector<PairTimeFile>& fileList, std::string& dropFileReason)
{
    int16_t latestFileId = fileList[0].fileId; // latest file
    // collect hilog file by file id
    SortByFileId(fileList);
    uint32_t latestIndex = GetIndexByFileId(fileList, latestFileId);
    CollectFileInfo collectFileInfo = {
        .latestIndex = latestIndex,
        .fileNum = latestFileNum,
    };
    CollectBeforeLatestFileId(packFileList, fileList, collectFileInfo, dropFileReason);
}

void RegularMatchedLogItem::CollectBeforeLatestFileId(std::list<LogPackUnit>& packFileList,
    const std::vector<PairTimeFile>& fileList, const CollectFileInfo& collectFileInfo, std::string& dropFileReason)
{
    auto iter = fileList.cbegin() + collectFileInfo.latestIndex;
    int16_t latestFileId = iter->fileId;
    uint64_t fileCount = 0;
    while (fileCount < collectFileInfo.fileNum && fileCount < fileList.size()) {
        // collect file id in [latestFileId - fileNum, latestFileId]
        if (!CheckFileId(iter->fileId, latestFileId - collectFileInfo.fileNum, latestFileId)) {
            HIVIEW_LOGI("latestFileId:%{public}d, fileId:%{public}d, fileNum:%{public}lu",
                latestFileId, iter->fileId, collectFileInfo.fileNum);
            break;
        }
        // collect file before faultTime
        if (collectFileInfo.faultTime > 0 && iter->time.tv_sec > collectFileInfo.faultTime) {
            HIVIEW_LOGI("fileTime:%{public}ld, faultTime:%{public}ld", iter->time.tv_sec, collectFileInfo.faultTime);
            break;
        }
        CollectSingleLogFile(*iter, packFileList, dropFileReason);
        ++fileCount;
        // hilog file cyclic overwriting, hilog.000 before is hilog.999
        iter = (iter == fileList.cbegin()) ? fileList.cend() - 1 : iter - 1;
    }
}

void RegularMatchedLogItem::CollectAfterLatestFileId(std::list<LogPackUnit>& packFileList,
    const std::vector<PairTimeFile>& fileList, const CollectFileInfo& collectFileInfo, std::string& dropFileReason)
{
    auto iter = fileList.cbegin() + collectFileInfo.latestIndex;
    int16_t latestFileId = iter->fileId;
    if (collectFileInfo.isBeforeFaultTime) {
        ++iter;
    }
    uint64_t fileCount = 0;
    while (fileCount < collectFileInfo.fileNum && fileCount < fileList.size()) {
        // hilog file cyclic overwriting, hilog.999 next is hilog.000
        if (iter == fileList.cend()) {
            iter = fileList.cbegin();
        }
        // collect file id in [latestFileId, latestFileId + fileNum]
        if (!CheckFileId(iter->fileId, latestFileId, latestFileId + collectFileInfo.fileNum)) {
            HIVIEW_LOGI("latestFileId:%{public}d, fileId:%{public}d, fileNum:%{public}lu",
                latestFileId, iter->fileId, collectFileInfo.fileNum);
            break;
        }
        // collect file after faultTime, if file time is 1970 need collect
        if (iter->time.tv_sec < collectFileInfo.faultTime &&
            iter->time.tv_sec > collectFileInfo.faultTime - SECONDS_PER_WEEK) {
            HIVIEW_LOGI("fileTime:%{public}ld, faultTime:%{public}ld", iter->time.tv_sec, collectFileInfo.faultTime);
            break;
        }
        CollectSingleLogFile(*iter, packFileList, dropFileReason);
        ++fileCount;
        ++iter;
    }
}

bool CommandLogItem::CheckExtra(const std::unordered_map<std::string, std::string>& paramMap,
    std::string& dropFileReason)
{
    if (!IsMatchExtraKey(paramMap, extraKey)) {
        RecordUncapturedLog(dropFileReason, output, "the extra key is not matched.");
        return false;
    }
    return true;
}

int CommandLogItem::CollectLogFile(std::list<LogPackUnit>& packFileList, std::string& dropFileReason)
{
    if (!CheckCmdValid(command)) {
        HIVIEW_LOGE("command is invalid: %{public}s", command.c_str());
        return COLLECT_LOG_FILE_ERROR;
    }
    if (output.find("/") != std::string::npos) {
        HIVIEW_LOGE("output is illeagel: %{public}s", output.c_str());
        return COLLECT_LOG_FILE_ERROR;
    }
    std::string outputDir = EngineUtils::GetLogPackTempDir() + "cmd_output/";
    if (!FileUtil::FileExists(outputDir) && !FileUtil::ForceCreateDirectory(outputDir, FileUtil::FILE_PERM_770)) {
        HIVIEW_LOGE("command output dir: %{public}s not exist.", outputDir.c_str());
        return COLLECT_LOG_FILE_ERROR;
    }
    std::string resultFilePath(outputDir);
    if (output.empty()) {
        resultFilePath.append("command_output_").append(std::to_string(rand())).append(".txt");
    } else {
        resultFilePath.append(output);
    }
    packFileList.emplace_back(LogPackUnit(resultFilePath, true));
    if (CommandExecotor::RunCmdToFile(command, resultFilePath, protectTime) != 0) {
        RecordUncapturedLog(dropFileReason, output, "run command failed.");
        return COLLECT_LOG_FILE_ERROR;
    }
    if (sleepTime > 0) {
        sleepTime = sleepTime > MAX_SLEEP_TIME ? MAX_SLEEP_TIME : sleepTime;
        HIVIEW_LOGD("start sleep, sleepTime:%{public}d, command:%{public}s.", sleepTime, command.c_str());
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepTime));
        HIVIEW_LOGD("end sleep.");
    }
    return COLLECT_LOG_FILE_SUCCESS;
}

std::string CommandLogItem::GetString()
{
    std::string str = std::to_string(static_cast<int>(type_)).
        append(command).append(output).append(std::to_string(sleepTime));
    return str;
}

bool CommandLogItem::CheckCmdValid(const std::string &command)
{
    if (command.empty()) {
        return false;
    }
    std::vector<std::string> splitCmd;
    StringUtil::SplitStr(command, " ", splitCmd);
    return VALID_COMMAND.find(splitCmd[0]) != VALID_COMMAND.end();
}
} // OHOS::HiviewDFX
