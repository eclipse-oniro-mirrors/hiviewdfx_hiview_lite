/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: fault log pack define
 * Create: 2024-12-13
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

#ifndef FAULT_LOG_PACK_COMMON_DEFINE_H
#define FAULT_LOG_PACK_COMMON_DEFINE_H

#include <string>
#include <time.h>

namespace OHOS {
namespace HiviewDFX {
namespace FaultLogPack {
struct FaultLogPackData {
    FaultLogPackData(const std::string& domain, const std::string& name)
        : domain(domain), name(name) {}
    std::string domain;
    std::string name;
    std::string eventId;
    uint64_t startTime = 0;
    uint64_t endTime = 0;
    std::string fileName;
    int64_t fileSize = 0;
    int32_t reason = 0;
    int32_t uid = 0;
};

// fault log pack error code
constexpr int32_t INVALID_ZIP_PATH = 1;
constexpr int32_t ZIP_CREATE_FAILED = 2;
constexpr int32_t AFTER_PACKING_CHECK_FAILED = 3;
constexpr int32_t EXCEEDED_MAX_FILE_SIZE  = 4;
constexpr int32_t RENAME_FILE_FAILED  = 5;
constexpr int32_t TRAFFIC_OVER_FLOW  = 6;

} // FaultLogPack
} // HiviewDFX
} // OHOS

#endif // FAULT_LOG_PACK_COMMON_DEFINE_H
