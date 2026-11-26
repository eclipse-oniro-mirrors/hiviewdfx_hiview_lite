/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: directory file search definition file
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

#ifndef DIRECTORY_FILE_SERACH_H
#define DIRECTORY_FILE_SERACH_H

#include <regex>
#include <string>
#include <vector>

namespace OHOS::HiviewDFX {
class PairTimeFile {
public:
    struct timespec time {0};
    int16_t fileId = 0;
    std::string fullPath;
    std::string destPathInZip;

    inline bool operator == (const PairTimeFile &timeFile) const
    {
        return (this->time.tv_sec == timeFile.time.tv_sec) && (this->time.tv_nsec == timeFile.time.tv_nsec);
    }
    inline bool operator < (const PairTimeFile &timeFile) const
    {
        return (this->time.tv_sec < timeFile.time.tv_sec) ||
            (this->time.tv_sec == timeFile.time.tv_sec && this->time.tv_nsec < timeFile.time.tv_nsec);
    }
    inline bool operator > (const PairTimeFile &timeFile) const
    {
        return (this->time.tv_sec > timeFile.time.tv_sec) ||
            (this->time.tv_sec == timeFile.time.tv_sec && this->time.tv_nsec > timeFile.time.tv_nsec);
    }
    inline bool operator <= (const PairTimeFile &timeFile) const
    {
        return (this->time.tv_sec < timeFile.time.tv_sec) ||
             (this->time.tv_sec == timeFile.time.tv_sec && this->time.tv_nsec <= timeFile.time.tv_nsec);
    }
    inline bool operator >= (const PairTimeFile &timeFile) const
    {
        return (this->time.tv_sec > timeFile.time.tv_sec) ||
            (this->time.tv_sec == timeFile.time.tv_sec && this->time.tv_nsec >= timeFile.time.tv_nsec);
    }
};

class DirectoryFileSearch {
public:
    DirectoryFileSearch() {};
    ~DirectoryFileSearch() {};

    void GetFileList(const std::string& directory, const std::string& pattern, std::vector<PairTimeFile>& fileList);
    uint32_t GetIndexOfLatestFileBeforeTime(const std::vector<PairTimeFile>& fileList, time_t time);

private:
    void RecuTraverseFolder(const std::string& folderName, std::regex& reg,
        std::vector<PairTimeFile>& fileList);
    void Calculate(const std::string& directory, const std::string& fileName, std::regex& reg,
        std::vector<PairTimeFile>& fileList);
    int16_t GetFileIdByName(const std::string fileName);

private:
    size_t lastLayerDirStartPos_ = 0; // start pos of last layer directory, eg, /a/b/c/, start pos is 5
    size_t directoryPos_ = 0;
};
}
#endif
