/*
 * Copyright (c) 2021-2026 Huawei Device Co., Ltd.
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

/* small设备插件静态链接保底文件
 *
 * 背景：事件链插件（sysevent_source/sys_dispatcher/event_validator/
 * privacy_controller/event_store/hiview_engine）以静态库形式链接进
 * hiview_small_exe，插件注册依赖REGISTER宏在各自源文件内生成的
 * g_staticPluginRegister静态对象（main前自注册到PluginFactory）。
 *
 * 问题：链接器按需从.a中提取目标文件，插件的注册对象无外部符号引用，
 * 会被直接丢弃，导致运行时PluginFactory查不到插件（LOAD_UNREGISTERED）、
 * 流水线装配失败、事件源转型失败。
 *
 * 方案：此处声明REGISTER宏生成的各注册类，并引用其GetObject地址
 * （不调用，无副作用），强制链接器保留插件.o中的注册对象。
 */

#include <memory>

#include "plugin.h"

namespace OHOS {
namespace HiviewDFX {
/* REGISTER(ClassName) 宏在插件源文件中展开生成的注册类声明
 * （见 base/include/plugin_factory.h），与各插件编译单元内定义一致 */
class RegisterSysEventSource {
public:
    static std::shared_ptr<Plugin> GetObject();
};
class RegisterSysEventDispatcher {
public:
    static std::shared_ptr<Plugin> GetObject();
};
class RegisterEventValidator {
public:
    static std::shared_ptr<Plugin> GetObject();
};
class RegisterPrivacyController {
public:
    static std::shared_ptr<Plugin> GetObject();
};
class RegisterSysEventStore {
public:
    static std::shared_ptr<Plugin> GetObject();
};
class RegisterFaultLogPackPlugin {
public:
    static std::shared_ptr<Plugin> GetObject();
};
} // namespace HiviewDFX
} // namespace OHOS

namespace {
using GetObjectPtr = std::shared_ptr<OHOS::HiviewDFX::Plugin>(*)();

/* 引用注册类成员函数地址，产生符号级依赖；编译为带重定位的常量数据，
 * 链接期即可保留插件目标文件（注册对象随其所在.o一并被链接） */
__attribute__((used)) const GetObjectPtr g_forceLinkPluginRegisters[] = {
    &OHOS::HiviewDFX::RegisterSysEventSource::GetObject,
    &OHOS::HiviewDFX::RegisterSysEventDispatcher::GetObject,
    &OHOS::HiviewDFX::RegisterEventValidator::GetObject,
    &OHOS::HiviewDFX::RegisterPrivacyController::GetObject,
    &OHOS::HiviewDFX::RegisterSysEventStore::GetObject,
    &OHOS::HiviewDFX::RegisterFaultLogPackPlugin::GetObject,
};
} // namespace
