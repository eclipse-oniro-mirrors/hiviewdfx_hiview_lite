/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: traffic database file stub (storage temporarily disabled)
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

#include "traffic_db_file.h"

#include "file_util.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
constexpr char DB_FILE_NAME[] = "traffic_control.db";
}

// The file-based db storage is temporarily disabled on small devices.
// Keep the interfaces as stubs: queries behave as if no record exists,
// while updates succeed silently so that the in-memory traffic date
// and quota logic of callers keeps working.

std::string TrafficDbFile::Init(const std::string& dirPath)
{
    if (dirPath.empty()) {
        return "";
    }
    return FileUtil::IncludeTrailingPathDelimiter(dirPath).append(DB_FILE_NAME);
}

bool TrafficDbFile::GetDate(const std::string& dbFilePath, int64_t& date)
{
    return false;
}

bool TrafficDbFile::UpdateDate(const std::string& dbFilePath, int64_t date)
{
    return true;
}

bool TrafficDbFile::GetUsedTraffic(const std::string& dbFilePath, const std::string& domain, TrafficUsed& used)
{
    return false;
}

bool TrafficDbFile::UpdateUsedTraffic(const std::string& dbFilePath, const std::string& domain, int64_t dailySize,
    int64_t weeklySize, int count, int64_t todayUsed)
{
    return true;
}

void TrafficDbFile::RemoveDailyDomainRecords(const std::string& dbFilePath)
{
}

void TrafficDbFile::RemoveWeeklyDomainRecords(const std::string& dbFilePath)
{
}

bool TrafficDbFile::GetDataEntries(const std::string& dbFilePath, std::vector<TrafficUsed>& entries)
{
    return false;
}
} // HiviewDFX
} // OHOS
