/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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
#include <memory>
#include <unistd.h>

#include "hiview_platform.h"
// 根目录 mini 版头已重命名为 hiview_service_mini.h（C struct HiviewService），
// 无同名冲突，此处直接命中 small 版 service/include/hiview_service.h（C++ class HiviewService）
#include "hiview_service.h"

#include "defines.h"
#include "hiview_logger.h"
#include "memory_util.h"
#include "samgr_lite.h"

DEFINE_LOG_TAG("HiView-Main");
using namespace OHOS::HiviewDFX;

// 对齐media_server/softbus_server等samgr宿主进程：SAMGR_Bootstrap完成进程内
// 已注册服务的Initialize(identity)及远端API注册（SAMGR_RegisterServiceApi），
// 否则其他进程GetDefaultFeatureApi查不到该服务。
// 注意：服务必须先经 InitSysEventService() 显式注册进进程内 samgr 向量——
// small 静态可执行不会遍历 .zinitcall 段（SYSEX_SERVICE_INIT 在此场景下不生效）。
extern "C" void __attribute__((weak)) OHOS_SystemInit(void)
{
    SAMGR_Bootstrap();
}

// sys_event_service_small.cpp：注册 SysEventService + default feature API
extern "C" void InitSysEventService(void);

int main(int argc __UNUSED, char* argv[] __UNUSED)
{
    if (MemoryUtil::DisableThreadCache() != 0 || MemoryUtil::DisableDelayFree() != 0) {
        HIVIEW_LOGW("Failed to optimize memory for current thread");
    }

    // samgr bootstrap 必须在主线程进入事件循环前执行：small 上 SysEventSource 无独立
    // 工作线程，StartEventSource 会以"当前线程"方式进入 EventServer::Start() 的 epoll
    // 死循环，InitEnvironment 不再返回（其末尾对 bootevent.samgr.ready 的等待只是延迟
    // 加载，无法保证 bootstrap 先行）。先显式注册 SysEventService，再由 bootstrap 触发
    // 服务 Initialize 及端点/远端注册；boss 线程自带 15s 注册重试窗口，可容忍
    // foundation(samgr server) 尚未就绪。
    InitSysEventService();
    OHOS_SystemInit();

    auto& hiview = HiviewPlatform::GetInstance();
    // parse configs and load plugin
    if (!hiview.InitEnvironment()) {
        HIVIEW_LOGW("Fail to init plugin environment. exit");
        _exit(-1); // user _exit to avoid double-free of HiviewPlatform
    }

    // start service
    std::unique_ptr<HiviewService> hiviewService(new HiviewService());
    hiviewService->StartService();

    // start main loop
    hiview.StartLoop();

    return 0;
}
