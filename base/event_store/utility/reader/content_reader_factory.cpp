/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include "content_reader_factory.h"

#include "base_def.h"
#include "content_reader_version_1.h"
#include "content_reader_version_2.h"
#include "content_reader_version_3.h"
#include "content_reader_version_4.h"

namespace OHOS {
namespace HiviewDFX {
void ContentReaderFactory::Register(int8_t version, std::shared_ptr<ContentReader> reader)
{
    readerMap_.insert(std::pair<int8_t, std::shared_ptr<ContentReader>>(version, reader));
}

std::shared_ptr<ContentReader> ContentReaderFactory::Get(int8_t version)
{
    auto itr = readerMap_.find(version);
    if (itr != readerMap_.end()) {
        return itr->second;
    }
    return nullptr;
}

/* small系统为静态链接：content_reader_version_*.cpp仅靠文件内REGISTER_CONTENT_READER
 * 宏的静态对象自注册，无显式符号引用，链接时会丢弃这些.o导致版本注册缺失、
 * 查询历史事件时ContentReaderFactory::Get返回空。故将注册收敛到本文件
 * （本.o因Get被引用必然链接），并通过make_shared显式引用各版本类，
 * 强制链接器拉入content_reader_version_*.cpp的实现代码。
 */
namespace EventStore {
const ReaderRegister g_contentReaderVersion1Register(EVENT_DATA_FORMATE_VERSION::VERSION1,
    std::make_shared<ContentReaderVersion1>());
const ReaderRegister g_contentReaderVersion2Register(EVENT_DATA_FORMATE_VERSION::VERSION2,
    std::make_shared<ContentReaderVersion2>());
const ReaderRegister g_contentReaderVersion3Register(EVENT_DATA_FORMATE_VERSION::VERSION3,
    std::make_shared<ContentReaderVersion3>());
const ReaderRegister g_contentReaderVersion4Register(EVENT_DATA_FORMATE_VERSION::VERSION4,
    std::make_shared<ContentReaderVersion4>());
} // namespace EventStore
} // HiviewDFX
} // namespace OHOS
