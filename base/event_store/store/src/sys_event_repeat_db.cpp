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

#include "sys_event_repeat_db.h"

namespace OHOS {
namespace HiviewDFX {
// The file-based db storage is temporarily disabled on small devices.
// Keep the interfaces as stubs so that the repeat guard logic is degraded
// to no-repeat-check instead of being broken.

SysEventRepeatDb::SysEventRepeatDb()
{
}

bool SysEventRepeatDb::Insert(const SysEventHashRecord &sysEventHashRecord)
{
    return true;
}

bool SysEventRepeatDb::Update(const SysEventHashRecord &sysEventHashRecord)
{
    return false;
}

int64_t SysEventRepeatDb::QueryHappentime(SysEventHashRecord &sysEventHashRecord)
{
    return 0;
}

void SysEventRepeatDb::CheckAndClearDb(const int64_t happentime)
{
}

void SysEventRepeatDb::Clear(const int64_t happentime)
{
}

void SysEventRepeatDb::Release()
{
}

} // HiviewDFX
} // OHOS
