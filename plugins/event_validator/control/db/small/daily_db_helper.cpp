/*
 * Copyright (c) 2024-2026 Huawei Device Co., Ltd.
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

#include "daily_db_helper.h"

namespace OHOS {
namespace HiviewDFX {
// The file-based db storage is temporarily disabled on small devices.
// Keep the interfaces as stubs: queries behave as if no record exists,
// so the daily controller works with its in-memory cache only.

DailyDbHelper::DailyDbHelper(const std::string& workPath) : workPath_(workPath)
{
}

int32_t DailyDbHelper::InsertEventInfo(const EventInfo& info)
{
    return 0;
}

int32_t DailyDbHelper::UpdateEventInfo(const EventInfo& info)
{
    return 0;
}

int32_t DailyDbHelper::QueryEventInfo(EventInfo& info)
{
    return 0;
}

bool DailyDbHelper::NeedReport(int64_t nowTime)
{
    return false;
}

void DailyDbHelper::Report()
{
}
} // namespace HiviewDFX
} // namespace OHOS
