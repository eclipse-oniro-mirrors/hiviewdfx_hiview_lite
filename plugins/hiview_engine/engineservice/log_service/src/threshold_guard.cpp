/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
 * Description: threshold manager
 * Author: dengchao
 * Create: 2022-06-07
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

// 裁剪说明：standard的threshold_guard.cpp依赖NativeRdb（经TrafficDatabaseHelper/\n// FaultLogPackDatabaseHelper），small适配后两者改为JSON文件存储（db/small/），
// 本文件逻辑不变，仅头文件依赖路径对齐hiview_lite。

#include "threshold_guard.h"

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <ctime>
#include <dirent.h>
#include <fstream>
#include <list>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

#include "engine_common_utils.h"
#include "engine_utils.h"
#include "event_reporter.h"
#include "fault_log_pack_database_helper.h"
#include "file_util.h"
#include "hisysevent.h"
#include "hiview_config_util.h"
#include "hiview_global.h"
#include "hiview_logger.h"
#include "parameter_ex.h"
#include "string_util.h"
#include "time_util.h"
#include "traffic_database_helper.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("Threshold-Guard");
namespace {
constexpr int STRF_LENGTH = 16;
constexpr int DAY_SECONDS = 3600 * 24;
constexpr int WEEK_SECONDS = 7 * DAY_SECONDS;
constexpr uint32_t MAX_REPORT_SIZE = 100;
constexpr uint64_t MAX_BACKUP_SIZE_IN_LOG_DIR = 20 * 1024 * 1024;
constexpr int64_t MAX_ALLOW_OVERFLOW_TRAFFIC = 10 * 1024 * 1024; //10m overage allowed
constexpr int64_t OVERFLOW_USED_TRAFFIC = 200 * 1024;  //the threshold is exceeded. 200K is consumed.
constexpr int64_t WEEK_DAYS = 7;
constexpr double TOTAL_DAILY_TRAFFIC_OVERFLOW_RATIO = 0.1;
constexpr double TOTAL_DAILY_TRAFFIC_USED_RATIO = 0.01;
constexpr char FIELD_DOMAIN[] = "domain"; // name of domain
constexpr char FIELD_TODAY_USED[] = "today_used"; // record today used traffic
constexpr char FIELD_COUNT[] = "count"; // record the number of zips that are successfully packed
constexpr char OWN_DOMAIN[] = "HIVIEW_LOG_SVC";
const std::string FAULTLOG_PATH = "/data/log/logpack/faultlog/";
const std::string FAULTLOG_TEMP_PATH = "/data/log/logpack/faultlog/temp/";
const std::string DFXLOG_PATH = "/data/log/logpack/faultlog/hiviewdfx/";
const std::string FAULTLOG_BACKUP_DIR = "/log/hiview/backup/faultlog/";
const std::unordered_set<std::string> DFXLOG_EVENT_NAMES = {"HIVIEWX_PACK_INFO", "FAULTLOG_PACK_INFO"};

inline int64_t GetTimestampZero()
{
    time_t tNow = time(nullptr);
    struct tm tmNow = {0};
    if (localtime_r(&tNow, &tmNow) == nullptr) {
        return -1;
    }
    tmNow.tm_hour = 0;
    tmNow.tm_min = 0;
    tmNow.tm_sec = 0;
    return mktime(&tmNow);
}

void RemoveFilesBeforeTimestamp(std::list<AgeFileInfo>& filesInfo,
    time_t baseTime, uint64_t& totalSize, std::vector<std::string>& removeFiles)
{
    for (auto ite = filesInfo.cbegin(); ite != filesInfo.cend();) {
        if (ite->modifyTime >= baseTime) {
            return;
        }
        if (FileUtil::RemoveFile(ite->path)) {
            removeFiles.emplace_back(FileUtil::ExtractFileName(ite->path));
            if (totalSize <= ite->size) {
                totalSize = 0;
                return;
            }
            totalSize -= ite->size;
        }
        filesInfo.erase(ite++);
    }
}

void RemoveFilesOverflow(std::list<AgeFileInfo>& filesInfo, uint64_t& totalSize,
    uint64_t maxSize, std::vector<std::string>& removeFiles)
{
    if (totalSize <= maxSize) {
        return;
    }
    time_t tNow = GetTimestampZero();
    time_t tBase = tNow - WEEK_SECONDS;
    RemoveFilesBeforeTimestamp(filesInfo, tBase, totalSize, removeFiles); // delete a week ago
    if (totalSize <= maxSize) {
        return;
    }
    while (tBase < tNow && totalSize > maxSize) {
        tBase += DAY_SECONDS;
        RemoveFilesBeforeTimestamp(filesInfo, tBase, totalSize, removeFiles); // delete a day of week
    }
    for (auto ite = filesInfo.cbegin(); ite != filesInfo.cend(); ++ite) {
        if (totalSize <= maxSize) {
            return;
        }
        if (FileUtil::RemoveFile(ite->path)) {
            removeFiles.emplace_back(FileUtil::ExtractFileName(ite->path));
            if (totalSize >= ite->size) {
                totalSize -= ite->size;
            } else {    // Impossible situation
                return;
            }
        }
    }
}

inline bool IsSameWeek(int64_t dbDate, int64_t today)
{
    const int yearOffset = 1000000;
    const int weekOffset = 100;
    return (dbDate / yearOffset == today / yearOffset) && (dbDate % weekOffset == today % weekOffset);
}
}

ThresholdGuard::ThresholdGuard()
{
}

bool ThresholdGuard::InitDb()
{
    std::string dbPath = HiviewGlobal::GetInstance()->GetHiViewDirectory(
        HiviewContext::DirectoryType::WORK_DIRECTORY) + "tc_db/";
    if (!FileUtil::FileExists(dbPath)) {
        if (!FileUtil::ForceCreateDirectory(dbPath)) {
            HIVIEW_LOGE("mkdir /tc_db/ failed");
            return false;
        }
    }
    TrafficDatabaseHelper::GetInstance().InitDbHelper(dbPath,
        StringUtil::StrToInt(TimeUtil::TimestampFormatToDate(time(nullptr), "%Y%m%d%U").c_str()));
    return true;
}

void ThresholdGuard::Init()
{
    if (!InitDb()) {
        HIVIEW_LOGE("init db failed.");
        return;
    }
}

void ThresholdGuard::HandleDbDateError(int64_t today)
{
    TrafficDatabaseHelper::GetInstance().RemoveDailyDomainRecords();
    trafficOverflowDomains_.clear();
    dailyTrafficOverflowDomains_.clear();
    TrafficDatabaseHelper::GetInstance().RemoveWeeklyDomainRecords();
    TrafficDatabaseHelper::GetInstance().UpdateDateInDb(today);
}

void ThresholdGuard::HandleNewDayTraffic(int64_t dbDate, int64_t today)
{
    ReportDailyTraffic();
    TrafficDatabaseHelper::GetInstance().RemoveDailyDomainRecords();
    trafficOverflowDomains_.clear();
    dailyTrafficOverflowDomains_.clear();
    if (!IsSameWeek(dbDate, today)) {
        HIVIEW_LOGI("new week, report and then remove weekly records");
        TrafficDatabaseHelper::GetInstance().RemoveWeeklyDomainRecords();
    }
    FaultLogPackDatabaseHelper::GetInstance().CloseDbAndMoveToUploadPath();
    EventReporter::ReportFaultLogPackMaintainInfo();
    TrafficDatabaseHelper::GetInstance().UpdateDateInDb(today);
}

bool ThresholdGuard::CheckTrafficOverflow(FaultLogPack::FaultLogPackData& packData)
{
    std::lock_guard<std::mutex> lock(thresholdMutex_);
    int64_t today = StringUtil::StrToInt(TimeUtil::TimestampFormatToDate(time(nullptr), "%Y%m%d%U"));
    int64_t dbDate = TrafficDatabaseHelper::GetInstance().GetDbDate();
    if (dbDate <= 0) {
        HIVIEW_LOGW("error db date, remove all records");
        HandleDbDateError(today);
        return false;
    }
    if (dbDate == today) {
        if (std::find(trafficOverflowDomains_.begin(), trafficOverflowDomains_.end(), packData.domain) !=
            trafficOverflowDomains_.end()) {
            return true;
        }
        int64_t dailyTraffic = 0;
        int64_t weeklyTraffic = 0;
        int count = 0;
        int64_t todayUsed = 0;
        TrafficDatabaseHelper::GetInstance().GetUsedTraffic(packData.domain, dailyTraffic,
                                                            weeklyTraffic, count, todayUsed);
        if (std::find(dailyTrafficOverflowDomains_.begin(), dailyTrafficOverflowDomains_.end(), packData.domain) !=
            dailyTrafficOverflowDomains_.end()) {
            return CheckWeeklyTrafficOverflow(packData.domain, weeklyTraffic, packData.name, dailyTraffic);
        }
        int64_t dailySize = configHelper_.GetDailySize(packData.domain);
        HIVIEW_LOGI("dailyTraffic:%{public}ld, dailySize:%{public}ld", dailyTraffic, dailySize);
        if (dailyTraffic >= dailySize) {
            dailyTrafficOverflowDomains_.emplace_back(packData.domain);
            return CheckWeeklyTrafficOverflow(packData.domain, weeklyTraffic, packData.name, dailyTraffic);
        }
        return false;
    } else {
        HIVIEW_LOGI("new day, report and then remove daily records");
        HandleNewDayTraffic(dbDate, today);
        return false;
    }
}

void ThresholdGuard::ReportOverflow(const std::string& domain, const std::string& eventName)
{
    HIVIEW_LOGI("report overflow, domain: %{public}s, name: %{public}s", domain.c_str(), eventName.c_str());
    HiSysEventWrite(OWN_DOMAIN, "PACKING_FAILED", HiSysEvent::EventType::FAULT,
        "DOMAIN", domain,
        "NAME", eventName,
        "REASON", "Insufficient traffic");
}

void ThresholdGuard::RemoveIfOverflow(const std::string& finalPath)
{
    uint64_t totalSize = 0; // total size of all files in faultlog dir
    std::list<AgeFileInfo> filesInfo;
    EngineCommonUtils::CollectFilesInfo(filesInfo, finalPath, totalSize);
    filesInfo.sort([](const AgeFileInfo& lhs, const AgeFileInfo& rhs) {
        return lhs.modifyTime < rhs.modifyTime;
    });
    std::vector<std::string> removeFiles;
    RemoveFilesOverflow(filesInfo, totalSize, configHelper_.GetMaxTotalSize(), removeFiles);
    uint32_t reportPos = 0;
    uint32_t filesNum = removeFiles.size();
    if (filesNum > 0) {
        HIVIEW_LOGI("report remove files, count: %{public}" PRIu32, filesNum);
    }
    std::vector<std::string> reportFiles; // vector for reporting
    while (reportPos < filesNum) {
        if (filesNum - reportPos < MAX_REPORT_SIZE) {
            reportFiles.assign(removeFiles.cbegin() + reportPos, removeFiles.cend());
            reportPos = filesNum;
        } else {
            reportFiles.assign(removeFiles.cbegin() + reportPos, removeFiles.cbegin() + reportPos + MAX_REPORT_SIZE);
            reportPos += MAX_REPORT_SIZE;
        }
        HiSysEventWrite(OWN_DOMAIN, "CLEAN_PACKAGES", HiSysEvent::EventType::STATISTIC,
            "NAMES", reportFiles,
            "COUNT", reportFiles.size());
        reportFiles.clear();
    }
}

std::string GetFaultlogDirByEvent(const FaultLogPack::FaultLogPackData& packData)
{
    if (packData.domain == "HIVIEWDFX" && (DFXLOG_EVENT_NAMES.find(packData.name) != DFXLOG_EVENT_NAMES.end())) {
        return DFXLOG_PATH;
    }
    return FAULTLOG_PATH;
}

std::string ThresholdGuard::GenerateFaultZipFileName(const std::string& domain, const std::string& eventName,
    const std::string& hashcode, const int32_t uid)
{
    if (!EngineUtils::CreateDirWithLogGroup(FAULTLOG_TEMP_PATH)) {
        HIVIEW_LOGE("create temp dir failed");
        return "";
    }
    std::string filePath{FAULTLOG_TEMP_PATH};
    std::string versionStr = Parameter::IsBetaVersion() ? "BETA-" : "COMMERCIAL-";
    filePath.append("FAULT-").append(versionStr).append(domain).append("-").append(eventName).append("-");
    if (!hashcode.empty()) {
        filePath.append(hashcode).append("-");
    }
    filePath.append(TimeUtil::TimestampFormatToDate(time(nullptr), "%Y%m%d%H%M%S")).
        append("-NORMAL-U").append(std::to_string(uid)).append(".zip");
    return filePath;
}

bool ThresholdGuard::IsExceededMaxFileSize(const FaultLogPack::FaultLogPackData& packData)
{
    return (!Parameter::IsBetaVersion()) && (configHelper_.GetMaxPackSize() < packData.fileSize);
}

void ThresholdGuard::GetRemainTraffic(const std::string &domain, int64_t& remainDaily, int64_t& remainWeekly)
{
    int64_t dailyTraffic = 0;
    int64_t weeklyTraffic = 0;
    int count = 0;
    int64_t todayUsed = 0;
    TrafficDatabaseHelper::GetInstance().GetUsedTraffic(domain, dailyTraffic, weeklyTraffic, count, todayUsed);
    int64_t dailSizeCfg = configHelper_.GetDailySize(domain);
    int64_t weeklySizeCfg = configHelper_.GetWeeklySize(domain);
    remainDaily = (dailSizeCfg > dailyTraffic) ? (dailSizeCfg - dailyTraffic) : 0;
    remainWeekly = (weeklySizeCfg  > weeklyTraffic) ? (weeklySizeCfg  - weeklyTraffic) : 0;
}

bool ThresholdGuard::IsExceedeRemainTraffic(const FaultLogPack::FaultLogPackData& packData)
{
    if (!Parameter::IsBetaVersion()) {
        return false;
    }
    int64_t remainDailyTraffic = 0;
    int64_t remainWeeklyTraffic = 0;
    GetRemainTraffic(packData.domain, remainDailyTraffic, remainWeeklyTraffic);
    int64_t remainTotalTraffic = remainDailyTraffic + remainWeeklyTraffic;
    int64_t exceedSize = (packData.fileSize > remainTotalTraffic) ? (packData.fileSize - remainTotalTraffic) : 0;
    if (exceedSize < MAX_ALLOW_OVERFLOW_TRAFFIC) {
        HIVIEW_LOGD("exceedSize Less than max overflow traffic");
        return false;
    }
    int64_t dailSizeCfg = configHelper_.GetDailySize(packData.domain);
    int64_t weeklySizeCfg = configHelper_.GetWeeklySize(packData.domain);
    int64_t totalDailyTraffic = dailSizeCfg + (weeklySizeCfg / WEEK_DAYS);
    if (exceedSize < static_cast<int64_t>(totalDailyTraffic * TOTAL_DAILY_TRAFFIC_OVERFLOW_RATIO)) {
        HIVIEW_LOGD("exceedSize Less than dailyTotalTraffic");
        return false;
    }
    //used traffic is max(200k, Daily traffic flow * 0.01)
    int64_t usedTotalDailyTraffic = static_cast<int64_t>(totalDailyTraffic * TOTAL_DAILY_TRAFFIC_USED_RATIO);
    int64_t usedThistimeTraffic = std::max(usedTotalDailyTraffic, OVERFLOW_USED_TRAFFIC);
    HiSysEventWrite(OWN_DOMAIN, "PACKING_FAILED", HiSysEvent::EventType::FAULT,
        "DOMAIN", packData.domain,
        "NAME", packData.name,
        "REASON", "last file overflow traffic",
        "USEDS", usedThistimeTraffic,
        "FILESIZE", packData.fileSize);
    UpdateTraffic(packData.domain, usedThistimeTraffic);
    return true;
}

void ThresholdGuard::UpdateTraffic(const std::string &domain, int64_t usedTraffic)
{
    int64_t remainDailyTraffic = 0;
    int64_t remainWeeklyTraffic = 0;
    GetRemainTraffic(domain, remainDailyTraffic, remainWeeklyTraffic);

    int64_t updateDailyTraffic = 0;
    int64_t updateWeeklyTraffic = 0;
    if (std::find(dailyTrafficOverflowDomains_.begin(), dailyTrafficOverflowDomains_.end(), domain) !=
        dailyTrafficOverflowDomains_.end()) {
        updateWeeklyTraffic = usedTraffic;
    } else {
        updateDailyTraffic = usedTraffic;
        if (usedTraffic > remainDailyTraffic) {
            dailyTrafficOverflowDomains_.emplace_back(domain);
            int64_t weeklySizeCfg = configHelper_.GetWeeklySize(domain);
            if (weeklySizeCfg > 0) {
                updateDailyTraffic = remainDailyTraffic;
                updateWeeklyTraffic = usedTraffic - remainDailyTraffic;
            }
        }
    }
    TrafficDatabaseHelper::GetInstance().UpdateUsedTraffic(domain, updateDailyTraffic, updateWeeklyTraffic);
}

void ThresholdGuard::CheckAfterPacking(FaultLogPack::FaultLogPackData& packData, const std::string& zipPath)
{
    std::lock_guard<std::mutex> lock(thresholdMutex_);
    packData.fileSize = static_cast<int64_t>(FileUtil::GetFileSize(zipPath));
    if (IsExceededMaxFileSize(packData)) {
        HIVIEW_LOGI("zip size overflow, %{public}s-%{public}s", packData.domain.c_str(), packData.name.c_str());
        FileUtil::RemoveFile(zipPath);
        packData.reason = FaultLogPack::EXCEEDED_MAX_FILE_SIZE;
        return;
    }

    if (IsExceedeRemainTraffic(packData)) {
        HIVIEW_LOGI("ExceedeRemainTraffic, %{public}s-%{public}s", packData.domain.c_str(), packData.name.c_str());
        FileUtil::RemoveFile(zipPath);
        packData.reason = FaultLogPack::TRAFFIC_OVER_FLOW;
        return;
    }

    std::string faultlogDir = GetFaultlogDirByEvent(packData);
    if (!EngineUtils::CreateDirWithLogGroup(faultlogDir)) {
        HIVIEW_LOGE("create fault dir: %{public}s failed.", faultlogDir.c_str());
    }
    std::string finalFullName =  faultlogDir + FileUtil::ExtractFileName(zipPath);
    if (!FileUtil::RenameFile(zipPath, finalFullName)) {
        HIVIEW_LOGE("rename file error, %{public}s-%{public}s, , ", packData.domain.c_str(), packData.name.c_str());
        FileUtil::RemoveFile(zipPath);
        packData.reason = FaultLogPack::RENAME_FILE_FAILED;
        return;
    }
    packData.fileName = FileUtil::ExtractFileName(finalFullName);
    if (Parameter::GetUserType() == Parameter::USER_TYPE_CHINA_COMMERCIAL &&
        (packData.domain == "RELIABILITY" || packData.domain == "KERNEL_VENDOR")) {
        BackUpInLogDir(finalFullName);
    }

    UpdateTraffic(packData.domain, packData.fileSize);
    HIVIEW_LOGI("zip size: %{public}" PRId64 ", %{public}s, %{public}s-%{public}s", packData.fileSize,
        finalFullName.c_str(), packData.domain.c_str(), packData.name.c_str());
    RemoveIfOverflow(FAULTLOG_PATH);
}

void ThresholdGuard::BackUpInLogDir(const std::string &filePath)
{
    if (!FileUtil::FileExists(FAULTLOG_BACKUP_DIR) &&
        !FileUtil::ForceCreateDirectory(FAULTLOG_BACKUP_DIR, FileUtil::FILE_PERM_770)) {
        HIVIEW_LOGE("create faultlog backup dir: %{public}s failed.", FAULTLOG_BACKUP_DIR.c_str());
        return;
    }
    uint64_t totalSize = 0; // total size of all files in log/hiview/backup dir
    std::list<AgeFileInfo> filesInfo;
    EngineCommonUtils::CollectFilesInfo(filesInfo, FAULTLOG_BACKUP_DIR, totalSize);
    filesInfo.sort([](const AgeFileInfo& lhs, const AgeFileInfo& rhs) {
        return lhs.modifyTime < rhs.modifyTime;
    });
    uint64_t fileSize = FileUtil::GetFileSize(filePath);
    totalSize += fileSize;
    std::vector<std::string> removeFiles;
    RemoveFilesOverflow(filesInfo, totalSize, MAX_BACKUP_SIZE_IN_LOG_DIR, removeFiles);
    if (FileUtil::CopyFile(filePath, FAULTLOG_BACKUP_DIR + FileUtil::ExtractFileName(filePath)) != 0) {
        HIVIEW_LOGW("failed to backup faultlog file=%{public}s", filePath.c_str());
    }
}

void ThresholdGuard::ReportDailyTraffic()
{
    std::vector<TrafficUsed> trafficUsedVec;
    if (!TrafficDatabaseHelper::GetInstance().GetDataEntries(trafficUsedVec)) {
        HIVIEW_LOGW("fail to get entry");
        return;
    }
    uint32_t size = trafficUsedVec.size();
    if (size == 0) {
        HIVIEW_LOGI("there is no traffic infomation to report");
        return;
    }
    std::vector<std::string> domains(size);
    std::vector<long> usedTraffics(size);
    std::vector<long> remainTraffics(size);
    std::vector<int> recordCounts(size);
    for (uint32_t i = 0; i < size; ++i) {
        domains[i] = trafficUsedVec[i].domain;
        usedTraffics[i] = trafficUsedVec[i].todayUsed;
        remainTraffics[i] = configHelper_.GetDailySize(domains[i]) + configHelper_.GetWeeklySize(domains[i])
            - trafficUsedVec[i].dailyUsed - trafficUsedVec[i].weeklyUsed;
        recordCounts[i] = trafficUsedVec[i].count;
    }
    HIVIEW_LOGI("report daily traffic, number of domains is: %{public}u", size);
    HiSysEventWrite(OWN_DOMAIN, "PACKAGES_TRAFFIC", HiSysEvent::EventType::STATISTIC,
        "DATE", TrafficDatabaseHelper::GetInstance().GetDbDate(),
        "DOMAINS", domains,
        "USEDS", usedTraffics,
        "REMAINS", remainTraffics,
        "COUNTS", recordCounts);
}

bool ThresholdGuard::CheckWeeklyTrafficOverflow(const std::string& domain, int64_t weeklyTrafficUsed,
    const std::string& eventName, int64_t dailyTrafficUsed)
{
    int64_t weeklySize = configHelper_.GetWeeklySize(domain);
    HIVIEW_LOGI("weeklySize:%{public}ld, weeklyTrafficUsed:%{public}ld, dailyTrafficUsed:%{public}ld",
        weeklySize, weeklyTrafficUsed, dailyTrafficUsed);
    if (weeklySize == 0 || weeklyTrafficUsed >  weeklySize) {
        if (weeklyTrafficUsed != 0 || dailyTrafficUsed != 0) {
            ReportOverflow(domain, eventName);
        }
        trafficOverflowDomains_.emplace_back(domain);
        return true;
    }
    return false;
}

void ThresholdGuard::ReInitConfig()
{
    configHelper_.ReInitConfig();
}
}
}
