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
#include "hiview_global.h"

namespace OHOS {
namespace HiviewDFX {
namespace {
std::unique_ptr<HiviewGlobal>& GetOrSetGlobalReference(std::unique_ptr<HiviewGlobal> ref, bool state = true)
{
    static std::unique_ptr<HiviewGlobal> globalRef = nullptr;
    if (!state) {
        globalRef = nullptr;
    } else if (ref != nullptr) {
        globalRef = std::move(ref);
    }
    return globalRef;
}
}

void HiviewGlobal::CreateInstance(HiviewContext& context)
{
    auto globalRef = std::make_unique<HiviewGlobal>(context);
    GetOrSetGlobalReference(std::move(globalRef));
}

void HiviewGlobal::ReleaseInstance()
{
    GetOrSetGlobalReference(nullptr, false);
}
// maybe null reference, check before use
std::unique_ptr<HiviewGlobal>& HiviewGlobal::GetInstance()
{
    return GetOrSetGlobalReference(nullptr);
}

std::string HiviewGlobal::GetHiViewDirectory(HiviewContext::DirectoryType type) const
{
    return context_.GetHiViewDirectory(type);
}

void HiviewGlobal::AddListenerInfo(uint32_t type, const std::string& name,
    const std::set<std::string>& eventNames, const std::map<std::string, DomainRule>& domainRulesMap)
{
    context_.AddListenerInfo(type, name, eventNames, domainRulesMap);
}

void HiviewGlobal::AddListenerInfo(uint32_t type, const std::string& name)
{
    context_.AddListenerInfo(type, name);
}
} // namespace HiviewDFX
} // namespace OHOS
