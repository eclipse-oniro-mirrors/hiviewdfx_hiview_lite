/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: fault log pack database file stub (storage temporarily disabled)
 * Create: 2024-10-31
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

#include "fault_log_pack_db_file.h"

namespace OHOS {
namespace HiviewDFX {
// The file-based db storage is temporarily disabled on small devices.
// Keep the interfaces as stubs so that callers compile and run unchanged.

std::string FaultLogPackDbFile::Init(const std::string& dirPath)
{
    return "";
}

void FaultLogPackDbFile::Replace(const std::string& dbFilePath,
    const FaultLogPack::FaultLogPackData& logPackData)
{
}
} // HiviewDFX
} // OHOS
