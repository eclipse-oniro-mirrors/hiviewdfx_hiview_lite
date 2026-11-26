/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: log item head file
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

#ifndef LOG_ITEM_H
#define LOG_ITEM_H

#include <climits>
#include <list>
#include <string>
#include <unordered_map>

#include "directory_file_search.h"

namespace OHOS::HiviewDFX {

enum LogPathType {
    UNKNOWN_LOG_PATH = -1,
    ABSOLUTE_FILE_LOG_PATH,
    DIR_PATTERN_LOG_PATH,
    CMD_LOG_PATH
};

/**
* Important: when add member to LogPathAttributes, we must init the member in function InitLogPathAttributes()
*/
struct LogPathAttributes {
    LogPathType logPathType = UNKNOWN_LOG_PATH;
    uint64_t latestNum = ULONG_MAX;
    uint64_t maxSize = ULONG_MAX;
    int protectTime = 0;
    int sleepTime = 0;
    std::string dirPath;
    std::string pattern;
    std::string extraKey;
    std::string fullPath;
    std::string cmdLine;
    std::string output;
    bool deleteFlag = false;
    bool cmdRelated = false;
    uint16_t before = 0; // number of log files before fault occurs
    uint16_t after = 0; // number of log files after fault occurs
    uint8_t level = 0; // log faule level: 0: invalid, 1: debug, 2: information, 3: general, 4: important, 5: critical
    uint8_t privacy = 0; // log privacy level: 0: invalid, 1: public, 2: protected, 3: sensitive, 4: secret
    uint16_t forwardTime = 0;
    uint16_t backwardTime = 0;
};

struct LogPackUnit {
    std::string logSrcPath_;
    bool isDelete_ = false;
    std::string logDestPath_;
    LogPackUnit(const std::string& logSrcPath, bool isDelete, const std::string& logDestPath = "")
        : logSrcPath_(logSrcPath), isDelete_(isDelete), logDestPath_(logDestPath) {};
};

struct CollectFileInfo {
    uint32_t latestIndex = 0; // index of latest file before fault time
    uint64_t fileNum = 0;
    time_t faultTime = 0;
    bool isBeforeFaultTime = true;

    CollectFileInfo(uint32_t latestIdx = 0, uint64_t num = 0, time_t faultTm = 0, bool before = true)
        : latestIndex(latestIdx), fileNum(num), faultTime(faultTm), isBeforeFaultTime(before) {}
};

class LogItem {
public:
    LogItem(const std::string& extraKey, const int userId, LogPathType type, bool cmdRelated)
        : extraKey(extraKey), userId_(userId), type_(type), cmdRelated_(cmdRelated) {};
    virtual ~LogItem() {};
    virtual int CollectLogFile(std::list<LogPackUnit>& packFileList, std::string& dropFileReason) = 0;
    virtual std::string GetString() = 0;
    virtual bool CheckExtra(const std::unordered_map<std::string, std::string>& paramMap,
        std::string& dropFileReason) = 0;
    size_t GetHash();
    LogPathType GetPathType();
    bool IsCmdRelated();

protected:
    std::string CheckAndReplaceValue(
        const std::string& srcStr, const std::unordered_map<std::string, std::string>& paramMap);

protected:
    std::string extraKey;
    int userId_;
    LogPathType type_;
    bool cmdRelated_;
};

class AbsoluteLogItem : public LogItem {
public:
    AbsoluteLogItem(const LogPathAttributes& logPathAttributes, int userId)
        : LogItem(logPathAttributes.extraKey, userId, LogPathType::ABSOLUTE_FILE_LOG_PATH,
        logPathAttributes.cmdRelated),
        filePath(logPathAttributes.fullPath), isDeleteAfterPackage(logPathAttributes.deleteFlag) {};
    ~AbsoluteLogItem() {};
    int CollectLogFile(std::list<LogPackUnit>& packFileList, std::string& dropFileReason) override;
    std::string GetString() override;
    bool CheckExtra(const std::unordered_map<std::string, std::string>& paramMap,
        std::string& dropFileReason) override;

private:
    std::string filePath;
    std::string replacedPath;
    bool isDeleteAfterPackage;
};

class RegularMatchedLogItem : public LogItem {
public:
    RegularMatchedLogItem(const LogPathAttributes& logPathAttributes, int userId)
        : LogItem(logPathAttributes.extraKey, userId, LogPathType::DIR_PATTERN_LOG_PATH,
        logPathAttributes.cmdRelated), directory(logPathAttributes.dirPath),
        pattern(logPathAttributes.pattern), latestFileNum(logPathAttributes.latestNum),
        singleFileMaxSize(logPathAttributes.maxSize), isDeleteAfterPackage(logPathAttributes.deleteFlag),
        faultTime(0), beforeFaultTimeFileNum(logPathAttributes.before),
        afterFaultTimeFileNum(logPathAttributes.after), forwardTime(logPathAttributes.forwardTime),
        backwardTime(logPathAttributes.backwardTime) {};
    ~RegularMatchedLogItem() {};
    int CollectLogFile(std::list<LogPackUnit>& packFileList, std::string& dropFileReason) override;
    std::string GetString() override;
    bool CheckExtra(const std::unordered_map<std::string, std::string>& paramMap,
        std::string& dropFileReason) override;

private:
    int CollectLogFileFromList(std::vector<PairTimeFile>& fileList,
        std::list<LogPackUnit>& packFileList, std::string& dropFileReason);
    bool CollectSingleLogFile(const PairTimeFile& fileInfo,
        std::list<LogPackUnit>& packFileList, std::string& dropFileReason);
    int CollectFileBasedOnFaultTime(std::list<LogPackUnit>& packFileList,
        std::vector<PairTimeFile>& fileList, std::string& dropFileReason);
    uint16_t CollectFileByTimeRange(std::list<LogPackUnit>& packFileList,
        const std::vector<PairTimeFile>& fileList, time_t minTime, time_t maxTime, std::string& dropFileReason);
    int CollectLatestFile(std::list<LogPackUnit>& packFileList, std::vector<PairTimeFile>& fileList,
        std::string& dropFileReason);
    void ParseFaultTime(const std::unordered_map<std::string, std::string>& paramMap);
    bool IsHilogFile();
    void CollectHilogFileBasedOnFaultTime(std::list<LogPackUnit>& packFileList, std::vector<PairTimeFile>& fileList,
        std::string& dropFileReason);
    void CollectLatestHilogFile(std::list<LogPackUnit>& packFileList, std::vector<PairTimeFile>& fileList,
        std::string& dropFileReason);
    void CollectBeforeLatestFileId(std::list<LogPackUnit>& packFileList, const std::vector<PairTimeFile>& fileList,
        const CollectFileInfo& collectFileInfo, std::string& dropFileReason);
    void CollectAfterLatestFileId(std::list<LogPackUnit>& packFileList, const std::vector<PairTimeFile>& fileList,
        const CollectFileInfo& collectFileInfo, std::string& dropFileReason);

private:
    std::string directory;
    std::string pattern;
    std::string replacedDir;
    std::string replacedPattern;
    uint64_t latestFileNum;
    uint64_t singleFileMaxSize;
    bool isDeleteAfterPackage;
    time_t faultTime;
    uint16_t beforeFaultTimeFileNum;
    uint16_t afterFaultTimeFileNum;
    uint16_t forwardTime;
    uint16_t backwardTime;
};

class CommandLogItem : public LogItem {
public:
    CommandLogItem(const LogPathAttributes& logPathAttributes, int userId)
        : LogItem(logPathAttributes.extraKey, userId, LogPathType::CMD_LOG_PATH, false),
        command(logPathAttributes.cmdLine), output(logPathAttributes.output),
        protectTime(logPathAttributes.protectTime), sleepTime(logPathAttributes.sleepTime) {};
    ~CommandLogItem() {};
    int CollectLogFile(std::list<LogPackUnit>& packFileList, std::string& dropFileReason) override;
    std::string GetString() override;
    bool CheckExtra(const std::unordered_map<std::string, std::string>& paramMap,
        std::string& dropFileReason) override;

private:
    bool CheckCmdValid(const std::string &command);

private:
    std::string command;
    std::string output;
    int protectTime;
    int sleepTime;
};

using LogItemPtr = std::shared_ptr<LogItem>;
}
#endif
