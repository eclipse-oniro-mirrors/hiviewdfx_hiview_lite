/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: fault log pack database file storage (small adaptation)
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

#ifndef HIVIEW_ENGINE_FAULT_LOG_PACK_DB_FILE_H
#define HIVIEW_ENGINE_FAULT_LOG_PACK_DB_FILE_H

#include <string>

#include "fault_log_pack_common_define.h"
#include "json/json.h"

namespace OHOS {
namespace HiviewDFX {
// {
//   "records": [{"domain":"RELIABILITY","name":"MEMORY_LEAK","event_id":"xxx",
//                "start_time":1730342638540,"end_time":1730342638540,
//                "file_name":"xxx_NORMAL.zip","file_size":15124,"reason":0}]
// }
class FaultLogPackDbFile {
public:
        static std::string Init(const std::string& dirPath);
    static void Replace(const std::string& dbFilePath, const FaultLogPack::FaultLogPackData& logPackData);

private:
    static bool Load(const std::string& dbFilePath, Json::Value& root);
    static bool Save(const std::string& dbFilePath, const Json::Value& root);
};
} // HiviewDFX
} // OHOS
#endif // HIVIEW_ENGINE_FAULT_LOG_PACK_DB_FILE_H
