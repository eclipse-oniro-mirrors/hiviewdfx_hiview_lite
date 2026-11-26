/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: directory file search implementation
 * Create: 2022-05-21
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

#include "directory_file_search.h"

#include <ctime>
#include <dirent.h>
#include <sys/stat.h>

#include "directory_ex.h"
#include "hiview_logger.h"
#include "string_util.h"

namespace OHOS::HiviewDFX {
namespace {
constexpr char HILOG_PRE[] = "hilog.";
constexpr char HILOG_KMSG_PRE[] = "hilog_kmsg.";
constexpr size_t HILOG_FILE_ID_SIZE = 3;
DEFINE_LOG_TAG("DirectoryFileSearch");
}

void DirectoryFileSearch::GetFileList(
    const std::string& directory, const std::string& pattern, std::vector<PairTimeFile>& fileList)
{
    if (directory.length() <= 1 || directory.find("/") != 0  || pattern.empty()) {
        HIVIEW_LOGI("params invalid.");
        return;
    }
    std::string dirWithoutLastSeperator = OHOS::ExcludeTrailingPathDelimiter(directory);
    lastLayerDirStartPos_ = dirWithoutLastSeperator.rfind("/") + 1;
    directoryPos_ = dirWithoutLastSeperator.length() + 1;
    std::string dirInConfig = OHOS::IncludeTrailingPathDelimiter(directory);
    std::regex reg = std::regex(pattern);
    RecuTraverseFolder(dirInConfig, reg, fileList);
    if (fileList.empty()) {
        return;
    }
    struct timespec timeNow {0};
    clock_gettime(CLOCK_REALTIME, &timeNow);
    if (timeNow.tv_sec <= 0) {
        return;
    }
    // reverse sort from latest to oldest
    sort(fileList.rbegin(), fileList.rend());
    auto iter = fileList.cbegin();
    while (iter != fileList.cend() && iter->time.tv_sec > timeNow.tv_sec) {
        ++iter;
    }
    fileList.erase(fileList.cbegin(), iter);
}

void DirectoryFileSearch::RecuTraverseFolder(const std::string& folderName,
    std::regex& reg, std::vector<PairTimeFile>& fileList)
{
    DIR *dir = opendir(folderName.c_str());
    if (dir == nullptr) {
        HIVIEW_LOGI("open directory failed. %{public}s", folderName.c_str());
        return;
    }
    for (auto *ent = readdir(dir); ent != nullptr; ent = readdir(dir)) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        if (ent->d_type == DT_DIR) {
            RecuTraverseFolder(folderName + ent->d_name + "/", reg, fileList);
        } else {
            Calculate(folderName, std::string(ent->d_name), reg, fileList);
        }
    }
    if (dir != nullptr) {
        closedir(dir);
    }
}

void DirectoryFileSearch::Calculate(const std::string& directory, const std::string& fileName, std::regex& reg,
    std::vector<PairTimeFile>& fileList)
{
    std::string fullPath = directory + fileName;
    std::string patternFileName = fullPath.substr(directoryPos_);
    if (!regex_match(patternFileName.c_str(), reg)) {
        return;
    }
    struct stat statBuf;
    PairTimeFile timeFile;
    if (lstat(fullPath.c_str(), &statBuf) == 0) {
        timeFile.time.tv_sec = statBuf.st_mtim.tv_sec;
        timeFile.time.tv_nsec = statBuf.st_mtim.tv_nsec;
    }
    timeFile.fullPath = fullPath;
    timeFile.destPathInZip = fullPath.substr(lastLayerDirStartPos_);
    if (directory == "/data/log/hilog/") {
        timeFile.fileId = GetFileIdByName(fileName);
    }
    fileList.push_back(timeFile);
}

int16_t DirectoryFileSearch::GetFileIdByName(const std::string fileName)
{
    if (fileName.find(HILOG_PRE) == 0) {
        std::string idStr = fileName.substr(strlen(HILOG_PRE), HILOG_FILE_ID_SIZE);
        return StringUtil::StrToInt(idStr);
    }
    if (fileName.find(HILOG_KMSG_PRE) == 0) {
        std::string idStr = fileName.substr(strlen(HILOG_KMSG_PRE), HILOG_FILE_ID_SIZE);
        return StringUtil::StrToInt(idStr);
    }
    return 0;
}

uint32_t DirectoryFileSearch::GetIndexOfLatestFileBeforeTime(const std::vector<PairTimeFile>& fileList, time_t time)
{
    for (auto iter = fileList.cbegin(); iter != fileList.cend(); ++iter) {
        if (iter->time.tv_sec <= time) {
            return iter - fileList.cbegin();
        }
    }
    return fileList.size();
}
}
