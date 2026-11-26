/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: fault log pack database definition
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

// 裁剪说明：standard的fault_log_pack_database_helper.cpp使用NativeRdb持久化打包记录，
// small设备裁剪native_rdb部件。本文件保留对外接口语义（Replace/CloseDbAndMoveToUploadPath），
// 存储实现委托给db/small/fault_log_pack_db_file.cpp的JSON文件存储。

#include "fault_log_pack_database_helper.h"

#include "file_util.h"
#include "fault_log_pack_db_file.h"
#include "hiview_db_util.h"
#include "hiview_logger.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("faultlogpack-Database");
namespace {
constexpr char DB_FILE_DIR[] = "/data/log/hiview/log_service/";
constexpr uint32_t MAX_FILE_NUMBER = 10;
}

std::string GetDbFilePath()
{
    return FaultLogPackDbFile::Init(DB_FILE_DIR);
}

void FaultLogPackDatabaseHelper::ExecuteDelayAction()
{
    // 文件存储无数据库连接，无需关闭动作
}

void FaultLogPackDatabaseHelper::Replace(const FaultLogPack::FaultLogPackData& logPackData)
{
    std::lock_guard<std::mutex> lockGuard(faultLogDbMutex_);
    FaultLogPackDbFile::Replace(GetDbFilePath(), logPackData);
}

void FaultLogPackDatabaseHelper::CloseDbAndMoveToUploadPath()
{
    std::lock_guard<std::mutex> lockGuard(faultLogDbMutex_);
    std::string uploadPath;
    HiviewDbUtil::InitDbUploadPath(DB_FILE_DIR, uploadPath);
    HiviewDbUtil::MoveDbFilesToUploadDir(DB_FILE_DIR, uploadPath);
    HiviewDbUtil::TryToAgeUploadDbFiles(uploadPath, MAX_FILE_NUMBER);
}
}
}
