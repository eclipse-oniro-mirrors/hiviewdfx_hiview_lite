/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Description: log task definition
 * Create: 2025-09-25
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

#ifndef LOG_SVC_LOG_TASK_DEFINITION_H
#define LOG_SVC_LOG_TASK_DEFINITION_H

namespace OHOS::HiviewDFX {
enum CLIENT_ID {
    CLIENT_BETA_CLUB = 1,
    CLIENT_REMOTE_LOG = 2,
    CLIENT_PROTOCOL_LOG = 3,
    CLIENT_DEVELOPER_LOG = 4,
    CLIENT_LOCAL_LOG = 5,
    CLIENT_COMMON_MODE = 6
};

enum TASK_TYPE {
    INVALID_TASK = 0,
    CONNECT_COMMERCIAL_TASK = 2,
    CONNECT_MIXED_TASK = 4,
    DISCONNECT_COMMERCIAL_TASK = 5,
    DISCONNECT_MIXED_TASK = 14,
    IOT_CROWD_TASK = 1001,
    IOT_SUGGESTION_TASK = 1002,
    IOT_REMOTE_TASK = 1003,
    EDM_REMOTE_TASK = 1004
};

constexpr int PACK_RESULT_SUCCESS = 0;
constexpr int PACK_RESULT_PACK_FAILED = 1;
constexpr int PACK_RESULT_EDM_PACK_FILE_EXISTS = 1001;
} // namespace OHOS::HiviewDFX
#endif  // LOG_SVC_LOG_TASK_DEFINITION_H
