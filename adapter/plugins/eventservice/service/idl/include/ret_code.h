/*
 * Copyright (c) 2022-2026 Huawei Device Co., Ltd.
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

#ifndef OHOS_HIVIEWDFX_HISYSEVENT_RET_H
#define OHOS_HIVIEWDFX_HISYSEVENT_RET_H

namespace OHOS {
namespace HiviewDFX {
static constexpr int32_t IPC_CALL_SUCCEED = 0;

static constexpr int32_t ERR_LISTENER_NOT_EXIST = -10;

static constexpr int32_t ERR_CAN_NOT_SEND_REQ = -17;
static constexpr int32_t ERR_CAN_NOT_READ_PARCEL = -18;
static constexpr int32_t ERR_NO_PERMISSION = -19;

static constexpr int32_t ERR_TOO_MANY_WATCH_RULES = -25;
static constexpr int32_t ERR_TOO_MANY_WATCHERS = -26;
static constexpr int32_t ERR_TOO_MANY_QUERY_RULES = -27;
} // namespace HiviewDFX
} // namespace OHOS

#endif // OHOS_HIVIEWDFX_HISYSEVENT_RET_H
