/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: hiview engine common utils (small device trimmed version)
 * Create: 2022-06-11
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

#include "engine_common_utils.h"

#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include "file_util.h"
#include "hiview_logger.h"

namespace OHOS::HiviewDFX {
DEFINE_LOG_TAG("Engine-Common-Utils");
namespace {
constexpr int DEFAULT_USERID = 0; // small设备无多用户，固定默认用户0
}

bool EngineCommonUtils::GetCurrentUserId(int &userId)
{
    // 裁剪说明：闭源依赖os_account_manager::QueryActiveOsAccountIds获取当前用户。
    // small（liteos_a）无多用户/系统账号能力，固定返回用户0，避免引入os_account_manager依赖。
    userId = DEFAULT_USERID;
    return true;
}

time_t GetModificationTime(const std::string& filePath)
{
    struct stat buf = {0};
    if (stat(filePath.c_str(), &buf) == 0) {
        return buf.st_mtime;
    }
    return -1;
}

void EngineCommonUtils::CollectFilesInfo(
    std::list<AgeFileInfo>& filesInfo, const std::string& path, uint64_t& totalSize)
{
    DIR* pDir = nullptr;
    struct dirent* pDirent = nullptr;
    if (pDir = opendir(path.c_str()); pDir == nullptr) {
        return;
    }
    while ((pDirent = readdir(pDir)) != nullptr) {
        if (strcmp(pDirent->d_name, ".") == 0 || strcmp(pDirent->d_name, "..") == 0) {
            continue;
        }
        if (pDirent->d_type != DT_DIR) {
            uint64_t fileSize = FileUtil::GetFileSize(path + pDirent->d_name);
            totalSize += fileSize;
            AgeFileInfo fileInfo {path + pDirent->d_name, fileSize, GetModificationTime(path + pDirent->d_name)};
            filesInfo.emplace_back(fileInfo);
        } else {
            CollectFilesInfo(filesInfo, path + pDirent->d_name + "/", totalSize);
        }
    }
    closedir(pDir);
}
}
