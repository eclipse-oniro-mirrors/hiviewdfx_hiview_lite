/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#include "encoded/raw_data_builder_json_parser.h"

// 测试链接支撑：lite构建下静态库编译标志未传播-std=c++17，constexpr静态成员
// 在C++14语义下无隐式inline，raw_data_builder_json_parser.o内statusTabs_的
// 初始化ODR引用这些常量符号，链接单元需要类外定义提供。本文件仅编入测试
// 目标（不进被测静态库，不影响被测源码与主构建），引用它的测试在其BUILD.gn
// 的sources中添加本文件。
namespace OHOS {
namespace HiviewDFX {
namespace EventRaw {
constexpr int RawDataBuilderJsonParser::CHAR_RANGE;
constexpr int RawDataBuilderJsonParser::STATUS_NUM;
constexpr int RawDataBuilderJsonParser::STATUS_NONE;
constexpr int RawDataBuilderJsonParser::STATUS_RUN;
constexpr int RawDataBuilderJsonParser::STATUS_KEY_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_VALUE_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_STRING_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_DOUBLE_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_INT_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_ARRAY_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_STRING_ITEM_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_DOUBLE_ITEM_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_INT_ITEM_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_ESCAPE_CHAR_PARSE;
constexpr int RawDataBuilderJsonParser::STATUS_ESCAPE_CHAR_ITEM_PARSE;
} // namespace EventRaw
} // namespace HiviewDFX
} // namespace OHOS
