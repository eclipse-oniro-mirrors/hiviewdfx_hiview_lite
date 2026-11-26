/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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

#ifndef BASE_EVENT_RAW_ENCODE_INCLUDE_RAW_DATA_BUILDER_H
#define BASE_EVENT_RAW_ENCODE_INCLUDE_RAW_DATA_BUILDER_H

#include <cstddef>
#include <cstdint>
#include <list>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>

#include "decoded/decoded_param.h"
#include "encoded/encoded_param.h"
#include "base/raw_data_base_def.h"
#include "base/raw_data.h"

namespace OHOS {
namespace HiviewDFX {
namespace EventRaw {
class RawDataBuilder {
public:
    RawDataBuilder() {};
    RawDataBuilder(std::shared_ptr<EventRaw::RawData> rawData);
    RawDataBuilder(const std::string& domain, const std::string& name, const int eventType);
    ~RawDataBuilder() = default;

public:
    std::shared_ptr<RawData> Build();
    std::shared_ptr<EncodedParam> GetValue(const std::string& key);
    struct HiSysEventHeader& GetHeader();
    struct TraceInfo& GetTraceInfo();
    std::string GetDomain();
    std::string GetName();
    int GetEventType();
    size_t GetParamCnt();
    bool IsBaseInfo(const std::string& key);

public:
    RawDataBuilder& AppendValue(std::shared_ptr<EncodedParam> param);
    RawDataBuilder& AppendDomain(const std::string& domain);
    RawDataBuilder& AppendName(const std::string& name);
    RawDataBuilder& AppendType(const int eventType);
    RawDataBuilder& AppendTimeStamp(const uint64_t timeStamp);
    RawDataBuilder& AppendTimeZone(const std::string& timeZone);
    RawDataBuilder& AppendTimeZone(const uint8_t timeZone);
    RawDataBuilder& AppendUid(const uint32_t uid);
    RawDataBuilder& AppendPid(const uint32_t pid);
    RawDataBuilder& AppendTid(const uint32_t tid);
    RawDataBuilder& AppendLog(const uint8_t log);
    RawDataBuilder& AppendId(const uint64_t id);
    RawDataBuilder& AppendId(const std::string& id);
    RawDataBuilder& AppendTraceId(const uint64_t traceId);
    RawDataBuilder& AppendSpanId(const uint32_t spanId);
    RawDataBuilder& AppendPSpanId(const uint32_t pSpanId);
    RawDataBuilder& AppendTraceFlag(const uint8_t traceFlag);
    RawDataBuilder& AppendTraceInfo(const uint64_t traceId, const uint32_t spanId,
        const uint32_t pSpanId, const uint8_t traceFlag);
    RawDataBuilder& RemoveParam(const std::string& paramName);

    template<typename T>
    bool ParseValueByKey(const std::string& key, T& dest)
    {
        if (IsBaseInfo(key)) {
            return GetBaseInfoValueByKey(key, dest);
        }
        return GetValueByKey(key, dest);
    }

    template<typename T>
    RawDataBuilder& AppendValue(const std::string& key, T val)
    {
        if (IsBaseInfo(key)) {
            return AppendBaseInfoValue(key, val);
        }
        return AppendValueByTag(key, val, typename ValueTagType<T>::type());
    }

private:
    struct TagString {};
    struct TagFloating {};
    struct TagSigned {};
    struct TagUnsigned {};
    struct TagArray {};

    template<typename T>
    struct ValueTagType {
        typedef typename std::conditional<IsString<T>::value, TagString,
            typename std::conditional<IsFloatingPointNum<T>::value, TagFloating,
            typename std::conditional<IsSameDecayed<T, bool>::value || IsSignedNum<T>::value, TagSigned,
            typename std::conditional<IsUnsignedNum<T>::value, TagUnsigned, TagArray>::type>::type>::type>::type type;
    };

    template<typename T>
    struct ArrayTagType {
        typedef typename std::conditional<IsSameDecayed<T, std::vector<std::string>>::value, TagString,
            typename std::conditional<IsFloatingPointNumArray<T>::value, TagFloating,
            typename std::conditional<IsSameDecayed<T, std::vector<bool>>::value || IsSignedNumArray<T>::value,
            TagSigned,
            typename std::conditional<IsUnsignedNumArray<T>::value, TagUnsigned, TagArray>::type>::type>::type>::type
            type;
    };

    template<typename T>
    RawDataBuilder& AppendValueByTag(const std::string& key, T val, TagString)
    {
        return AppendValue(std::make_shared<StringEncodedParam>(key, std::string(val)));
    }

    template<typename T>
    RawDataBuilder& AppendValueByTag(const std::string& key, T val, TagFloating)
    {
        return AppendValue(std::make_shared<FloatingNumberEncodedParam<double>>(key, static_cast<double>(val)));
    }

    template<typename T>
    RawDataBuilder& AppendValueByTag(const std::string& key, T val, TagSigned)
    {
        return AppendValue(std::make_shared<SignedVarintEncodedParam<int64_t>>(key, static_cast<int64_t>(val)));
    }

    template<typename T>
    RawDataBuilder& AppendValueByTag(const std::string& key, T val, TagUnsigned)
    {
        return AppendValue(std::make_shared<UnsignedVarintEncodedParam<uint64_t>>(key,
            static_cast<uint64_t>(val)));
    }

    template<typename T>
    RawDataBuilder& AppendValueByTag(const std::string& key, T val, TagArray)
    {
        return AppendArrayValue(key, val);
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateType(const T val)
    {
        return AppendType(static_cast<int>(val));
    }

    template<typename T>
    typename std::enable_if<!IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateType(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateUid(const T val)
    {
        return AppendUid(static_cast<uint32_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateUid(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateLog(const T val)
    {
        return AppendLog(static_cast<uint8_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateLog(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdatePid(const T val)
    {
        return AppendPid(static_cast<uint32_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdatePid(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateTid(const T val)
    {
        return AppendTid(static_cast<uint32_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateTid(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsString<T>::value, RawDataBuilder&>::type UpdateId(const T val)
    {
        return AppendId(val);
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateId(const T val)
    {
        return AppendId(static_cast<uint64_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsString<T>::value && !IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateId(const T)
    {
        return *this;
    }

    template<typename T>
    void TransHexStrToNum(const std::string& hexStr, T& num)
    {
        std::stringstream ss;
        ss << std::hex << hexStr;
        ss >> num >> std::dec;
    }

    template<typename T>
    typename std::enable_if<IsString<T>::value, RawDataBuilder&>::type UpdateTraceId(const T val)
    {
        uint64_t traceId = 0;
        TransHexStrToNum(val, traceId);
        return AppendTraceId(traceId);
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateTraceId(const T val)
    {
        return AppendTraceId(static_cast<uint64_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsString<T>::value && !IsUnsignedNum<T>::value, RawDataBuilder&>::type
    UpdateTraceId(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsString<T>::value, RawDataBuilder&>::type UpdateSpanId(const T val)
    {
        uint32_t spanId = 0;
        TransHexStrToNum(val, spanId);
        return AppendSpanId(spanId);
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateSpanId(const T val)
    {
        return AppendSpanId(static_cast<uint32_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsString<T>::value && !IsUnsignedNum<T>::value, RawDataBuilder&>::type
    UpdateSpanId(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsString<T>::value, RawDataBuilder&>::type UpdatePSpanId(const T val)
    {
        uint32_t pSpanId = 0;
        TransHexStrToNum(val, pSpanId);
        return AppendPSpanId(pSpanId);
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdatePSpanId(const T val)
    {
        return AppendPSpanId(static_cast<uint32_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsString<T>::value && !IsUnsignedNum<T>::value, RawDataBuilder&>::type
    UpdatePSpanId(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateTraceFlag(const T val)
    {
        return AppendTraceFlag(static_cast<uint8_t>(val));
    }

    template<typename T>
    typename std::enable_if<!IsUnsignedNum<T>::value, RawDataBuilder&>::type UpdateTraceFlag(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsString<T>::value, RawDataBuilder&>::type UpdateDomain(const T val)
    {
        return AppendDomain(val);
    }

    template<typename T>
    typename std::enable_if<!IsString<T>::value, RawDataBuilder&>::type UpdateDomain(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsString<T>::value, RawDataBuilder&>::type UpdateName(const T val)
    {
        return AppendName(val);
    }

    template<typename T>
    typename std::enable_if<!IsString<T>::value, RawDataBuilder&>::type UpdateName(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsSameDecayed<T, uint64_t>::value, RawDataBuilder&>::type UpdateTimeStamp(const T val)
    {
        return AppendTimeStamp(val);
    }

    template<typename T>
    typename std::enable_if<!IsSameDecayed<T, uint64_t>::value, RawDataBuilder&>::type UpdateTimeStamp(const T)
    {
        return *this;
    }

    template<typename T>
    typename std::enable_if<IsString<T>::value, RawDataBuilder&>::type UpdateTimeZoneStr(const T val)
    {
        return AppendTimeZone(val);
    }

    template<typename T>
    typename std::enable_if<!IsString<T>::value, RawDataBuilder&>::type UpdateTimeZoneStr(const T)
    {
        return *this;
    }

    template<typename T>
    RawDataBuilder& AppendArrayValue(const std::string& key, T val)
    {
        return AppendArrayValueByTag(key, val, typename ArrayTagType<T>::type());
    }

    template<typename T>
    RawDataBuilder& AppendArrayValueByTag(const std::string& key, T val, TagString)
    {
        return AppendValue(std::make_shared<StringEncodedArrayParam>(key, val));
    }

    template<typename T>
    RawDataBuilder& AppendArrayValueByTag(const std::string& key, T val, TagFloating)
    {
        std::vector<double> dVector;
        for (auto item : val) {
            dVector.push_back(static_cast<double>(item));
        }
        return AppendValue(std::make_shared<FloatingNumberEncodedArrayParam<double>>(key, dVector));
    }

    template<typename T>
    RawDataBuilder& AppendArrayValueByTag(const std::string& key, T val, TagSigned)
    {
        std::vector<int64_t> i64Vector;
        for (auto item : val) {
            i64Vector.push_back(static_cast<int64_t>(item));
        }
        return AppendValue(std::make_shared<SignedVarintEncodedArrayParam<int64_t>>(key, i64Vector));
    }

    template<typename T>
    RawDataBuilder& AppendArrayValueByTag(const std::string& key, T val, TagUnsigned)
    {
        std::vector<uint64_t> i64Vector;
        for (auto item : val) {
            i64Vector.push_back(static_cast<uint64_t>(item));
        }
        return AppendValue(std::make_shared<UnsignedVarintEncodedArrayParam<uint64_t>>(key, i64Vector));
    }

    template<typename T>
    RawDataBuilder& AppendArrayValueByTag(const std::string& key, T, TagArray)
    {
        return *this;
    }

    template<typename T>
    void InitBaseAppendHandlers(std::unordered_map<std::string, std::function<RawDataBuilder&(T)>>& handlers)
    {
        handlers.emplace(BASE_INFO_KEY_DOMAIN, [this] (T val) -> RawDataBuilder& {
            return this->UpdateDomain(val);
        });
        handlers.emplace(BASE_INFO_KEY_NAME, [this] (T val) -> RawDataBuilder& {
            return this->UpdateName(val);
        });
        handlers.emplace(BASE_INFO_KEY_TYPE, [this] (T val) -> RawDataBuilder& {
            return this->UpdateType(val);
        });
        handlers.emplace(BASE_INFO_KEY_TIME_STAMP, [this] (T val) -> RawDataBuilder& {
            return this->UpdateTimeStamp(val);
        });
        handlers.emplace(BASE_INFO_KEY_TIME_ZONE, [this] (T val) -> RawDataBuilder& {
            return this->UpdateTimeZoneStr(val);
        });
    }

    template<typename T>
    void InitIdInfoAppendHandlers(std::unordered_map<std::string, std::function<RawDataBuilder&(T)>>& handlers)
    {
        handlers.emplace(BASE_INFO_KEY_ID, [this] (T val) -> RawDataBuilder& {
            return this->UpdateId(val);
        });
        handlers.emplace(BASE_INFO_KEY_PID, [this] (T val) -> RawDataBuilder& {
            return this->UpdatePid(val);
        });
        handlers.emplace(BASE_INFO_KEY_TID, [this] (T val) -> RawDataBuilder& {
            return this->UpdateTid(val);
        });
        handlers.emplace(BASE_INFO_KEY_UID, [this] (T val) -> RawDataBuilder& {
            return this->UpdateUid(val);
        });
        handlers.emplace(BASE_INFO_KEY_LOG, [this] (T val) -> RawDataBuilder& {
            return this->UpdateLog(val);
        });
        handlers.emplace(BASE_INFO_KEY_TRACE_ID, [this] (T val) -> RawDataBuilder& {
            return this->UpdateTraceId(val);
        });
        handlers.emplace(BASE_INFO_KEY_SPAN_ID, [this] (T val) -> RawDataBuilder& {
            return this->UpdateSpanId(val);
        });
        handlers.emplace(BASE_INFO_KEY_PARENT_SPAN_ID, [this] (T val) -> RawDataBuilder& {
            return this->UpdatePSpanId(val);
        });
        handlers.emplace(BASE_INFO_KEY_TRACE_FLAG, [this] (T val) -> RawDataBuilder& {
            return this->UpdateTraceFlag(val);
        });
    }

    template<typename T>
    RawDataBuilder& AppendBaseInfoValue(const std::string& key, T val)
    {
        std::unordered_map<std::string, std::function<RawDataBuilder&(T)>> appendHandlers;
        InitBaseAppendHandlers(appendHandlers);
        InitIdInfoAppendHandlers(appendHandlers);
        auto iter = appendHandlers.find(key);
        return (iter == appendHandlers.end()) ? *this : iter->second(val);
    }

    template<typename T>
    static typename std::enable_if<IsSameDecayed<T, std::vector<uint64_t>>::value, bool>::type
    ReadAsUint64Vec(std::shared_ptr<EncodedParam> param, T& val)
    {
        param->AsUint64Vec(val);
        return true;
    }

    template<typename T>
    static typename std::enable_if<!IsSameDecayed<T, std::vector<uint64_t>>::value, bool>::type
    ReadAsUint64Vec(std::shared_ptr<EncodedParam>, T&)
    {
        return false;
    }

    template<typename T>
    static typename std::enable_if<IsSameDecayed<T, std::vector<int64_t>>::value, bool>::type
    ReadAsInt64Vec(std::shared_ptr<EncodedParam> param, T& val)
    {
        param->AsInt64Vec(val);
        return true;
    }

    template<typename T>
    static typename std::enable_if<!IsSameDecayed<T, std::vector<int64_t>>::value, bool>::type
    ReadAsInt64Vec(std::shared_ptr<EncodedParam>, T&)
    {
        return false;
    }

    template<typename T>
    static typename std::enable_if<IsSameDecayed<T, std::vector<double>>::value, bool>::type
    ReadAsDoubleVec(std::shared_ptr<EncodedParam> param, T& val)
    {
        param->AsDoubleVec(val);
        return true;
    }

    template<typename T>
    static typename std::enable_if<!IsSameDecayed<T, std::vector<double>>::value, bool>::type
    ReadAsDoubleVec(std::shared_ptr<EncodedParam>, T&)
    {
        return false;
    }

    template<typename T>
    static typename std::enable_if<IsSameDecayed<T, std::vector<std::string>>::value, bool>::type
    ReadAsStringVec(std::shared_ptr<EncodedParam> param, T& val)
    {
        param->AsStringVec(val);
        return true;
    }

    template<typename T>
    static typename std::enable_if<!IsSameDecayed<T, std::vector<std::string>>::value, bool>::type
    ReadAsStringVec(std::shared_ptr<EncodedParam>, T&)
    {
        return false;
    }

    template<typename T>
    bool GetArrayValueByKey(std::shared_ptr<EncodedParam> encodedParam, T& val)
    {
        std::unordered_map<DataCodedType,
            std::function<bool(std::shared_ptr<EncodedParam>, T&)>> getFuncs = {
            {DataCodedType::UNSIGNED_VARINT_ARRAY, [] (std::shared_ptr<EncodedParam> param, T& val) {
                    return ReadAsUint64Vec(param, val);
                }
            },
            {DataCodedType::SIGNED_VARINT_ARRAY, [] (std::shared_ptr<EncodedParam> param, T& val) {
                    return ReadAsInt64Vec(param, val);
                }
            },
            {DataCodedType::FLOATING_ARRAY, [] (std::shared_ptr<EncodedParam> param, T& val) {
                    return ReadAsDoubleVec(param, val);
                }
            },
            {DataCodedType::DSTRING_ARRAY, [] (std::shared_ptr<EncodedParam> param, T& val) {
                    return ReadAsStringVec(param, val);
                }
            }
        };
        auto iter = getFuncs.find(encodedParam->GetDataCodedType());
        return (iter == getFuncs.end()) ? false : iter->second(encodedParam, val);
    }

    template<typename T>
    static typename std::enable_if<IsSameDecayed<T, uint64_t>::value, bool>::type
    ReadAsUint64(std::shared_ptr<EncodedParam> param, T& val)
    {
        param->AsUint64(val);
        return true;
    }

    template<typename T>
    static typename std::enable_if<!IsSameDecayed<T, uint64_t>::value, bool>::type
    ReadAsUint64(std::shared_ptr<EncodedParam>, T&)
    {
        return false;
    }

    template<typename T>
    static typename std::enable_if<IsSameDecayed<T, int64_t>::value, bool>::type
    ReadAsInt64(std::shared_ptr<EncodedParam> param, T& val)
    {
        param->AsInt64(val);
        return true;
    }

    template<typename T>
    static typename std::enable_if<!IsSameDecayed<T, int64_t>::value, bool>::type
    ReadAsInt64(std::shared_ptr<EncodedParam>, T&)
    {
        return false;
    }

    template<typename T>
    static typename std::enable_if<IsSameDecayed<T, double>::value, bool>::type
    ReadAsDouble(std::shared_ptr<EncodedParam> param, T& val)
    {
        param->AsDouble(val);
        return true;
    }

    template<typename T>
    static typename std::enable_if<!IsSameDecayed<T, double>::value, bool>::type
    ReadAsDouble(std::shared_ptr<EncodedParam>, T&)
    {
        return false;
    }

    template<typename T>
    static typename std::enable_if<IsSameDecayed<T, std::string>::value, bool>::type
    ReadAsString(std::shared_ptr<EncodedParam> param, T& val)
    {
        param->AsString(val);
        return true;
    }

    template<typename T>
    static typename std::enable_if<!IsSameDecayed<T, std::string>::value, bool>::type
    ReadAsString(std::shared_ptr<EncodedParam>, T&)
    {
        return false;
    }

    template<typename T>
    bool GetValueByKey(const std::string& key, T& val)
    {
        auto encodedParam = GetValue(key);
        if (encodedParam == nullptr) {
            return false;
        }
        std::unordered_map<DataCodedType, std::function<bool(std::shared_ptr<EncodedParam>, T&)>> getFuncs = {
            {DataCodedType::UNSIGNED_VARINT, [] (std::shared_ptr<EncodedParam> param, T& val) {
                    return ReadAsUint64(param, val);
                }
            },
            {DataCodedType::SIGNED_VARINT, [] (std::shared_ptr<EncodedParam> param, T& val) {
                    return ReadAsInt64(param, val);
                }
            },
            {DataCodedType::FLOATING, [] (std::shared_ptr<EncodedParam> param, T& val) {
                    return ReadAsDouble(param, val);
                }
            },
            {DataCodedType::DSTRING, [] (std::shared_ptr<EncodedParam> param, T& val) {
                    return ReadAsString(param, val);
                }
            }
        };
        auto iter = getFuncs.find(encodedParam->GetDataCodedType());
        return (iter == getFuncs.end()) ? GetArrayValueByKey(encodedParam, val) : iter->second(encodedParam, val);
    }

    template<typename T, typename V>
    typename std::enable_if<IsSameDecayed<T, std::string>::value, bool>::type
    ParseAndSetTraceInfo(T& to, V from)
    {
        to = TransNumToHexStr(from);
        return true;
    }

    template<typename T, typename V>
    typename std::enable_if<!IsSameDecayed<T, std::string>::value, bool>::type
    ParseAndSetTraceInfo(T& to, V from)
    {
        return ParseValue(to, from);
    }

    template<typename T>
    bool GetBaseInfoValueByKey(const std::string& key, T& val)
    {
        std::unordered_map<std::string, std::function<bool(T&)>> parseFuncs;
        parseFuncs.emplace(BASE_INFO_KEY_DOMAIN, [this] (T& val) -> bool {
            return this->ParseValue(val, std::string(header_.domain));
        });
        parseFuncs.emplace(BASE_INFO_KEY_NAME, [this] (T& val) -> bool {
            return this->ParseValue(val, std::string(header_.name));
        });
        parseFuncs.emplace(BASE_INFO_KEY_TYPE, [this] (T& val) -> bool {
            int type = static_cast<int>(header_.type) + 1;
            return this->ParseValue(val, type);
        });
        parseFuncs.emplace(BASE_INFO_KEY_TIME_STAMP, [this] (T& val) -> bool {
            return this->ParseValue(val, header_.timestamp);
        });
        parseFuncs.emplace(BASE_INFO_KEY_TIME_ZONE, [this] (T& val) -> bool {
            return this->ParseTimeZoneFromHeader(val);
        });
        parseFuncs.emplace(BASE_INFO_KEY_ID, [this] (T& val) -> bool {
            return this->ParseValue(val, header_.id);
        });
        parseFuncs.emplace(BASE_INFO_KEY_PID, [this] (T& val) -> bool {
            return this->ParseValue(val, header_.pid);
        });
        parseFuncs.emplace(BASE_INFO_KEY_TID, [this] (T& val) -> bool {
            return this->ParseValue(val, header_.tid);
        });
        parseFuncs.emplace(BASE_INFO_KEY_UID, [this] (T& val) -> bool {
            return this->ParseValue(val, header_.uid);
        });
        parseFuncs.emplace(BASE_INFO_KEY_LOG, [this] (T& val) -> bool {
            return this->ParseValue(val, header_.log);
        });
        parseFuncs.emplace(BASE_INFO_KEY_TRACE_ID, [this] (T& val) -> bool {
            return this->ParseAndSetTraceInfo(val, traceInfo_.traceId);
        });
        parseFuncs.emplace(BASE_INFO_KEY_SPAN_ID, [this] (T& val) -> bool {
            return this->ParseAndSetTraceInfo(val, traceInfo_.spanId);
        });
        parseFuncs.emplace(BASE_INFO_KEY_PARENT_SPAN_ID, [this] (T& val) -> bool {
            return this->ParseAndSetTraceInfo(val, traceInfo_.pSpanId);
        });
        parseFuncs.emplace(BASE_INFO_KEY_TRACE_FLAG, [this] (T& val) -> bool {
            return this->PareTraceFlagFromHeader(val);
        });
        auto iter = parseFuncs.find(key);
        return (iter == parseFuncs.end()) ? false : iter->second(val);
    }

    template<typename T, typename V>
    typename std::enable_if<IsSameDecayed<T, V>::value, bool>::type
    ParseValue(T& to, V from)
    {
        to = from;
        return true;
    }

    template<typename T, typename V>
    typename std::enable_if<!IsSameDecayed<T, V>::value &&
        ((IsSignedNum<T>::value && IsSignedNum<V>::value) ||
        (IsUnsignedNum<T>::value && IsUnsignedNum<V>::value)), bool>::type
    ParseValue(T& to, V from)
    {
        to = static_cast<typename DecayedType<T>::type>(from);
        return true;
    }

    template<typename T, typename V>
    typename std::enable_if<!IsSameDecayed<T, V>::value &&
        !((IsSignedNum<T>::value && IsSignedNum<V>::value) ||
        (IsUnsignedNum<T>::value && IsUnsignedNum<V>::value)), bool>::type
    ParseValue(T&, V)
    {
        return false;
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, bool>::type
    ParseTimeZoneFromHeader(T& val)
    {
        val = static_cast<typename DecayedType<T>::type>(header_.timeZone);
        return true;
    }

    template<typename T>
    typename std::enable_if<IsString<T>::value, bool>::type
    ParseTimeZoneFromHeader(T& val)
    {
        val = ParseTimeZone(header_.timeZone);
        return true;
    }

    template<typename T>
    typename std::enable_if<!IsUnsignedNum<T>::value && !IsString<T>::value, bool>::type
    ParseTimeZoneFromHeader(T&)
    {
        return false;
    }

    template<typename T>
    typename std::enable_if<IsUnsignedNum<T>::value, bool>::type
    PareTraceFlagFromHeader(T& val)
    {
        val = static_cast<typename DecayedType<T>::type>(traceInfo_.traceFlag);
        return true;
    }

    template<typename T>
    typename std::enable_if<!IsUnsignedNum<T>::value, bool>::type
    PareTraceFlagFromHeader(T&)
    {
        return false;
    }

    bool BuildHeader(std::shared_ptr<RawData> dest);
    bool BuildCustomizedParams(std::shared_ptr<RawData> dest);
    void InitValueParams(const std::vector<std::shared_ptr<DecodedParam>>& params);
    void InitArrayValueParams(const std::vector<std::shared_ptr<DecodedParam>>& params);

private:
    struct HiSysEventHeader header_ = {};
    struct TraceInfo traceInfo_ = {};
    std::list<std::shared_ptr<EncodedParam>> allParams_;
    std::mutex paramsOptMtx_;
};
extern template void RawDataBuilder::InitIdInfoAppendHandlers<char const*>(
    std::unordered_map<std::string, std::function<RawDataBuilder&(char const*)>>&);
extern template void RawDataBuilder::InitIdInfoAppendHandlers<std::string>(
    std::unordered_map<std::string, std::function<RawDataBuilder&(std::string)>>&);
extern template void RawDataBuilder::InitIdInfoAppendHandlers<uint64_t>(
    std::unordered_map<std::string, std::function<RawDataBuilder&(uint64_t)>>&);
extern template RawDataBuilder& RawDataBuilder::AppendValue<double>(const std::string&, double);
extern template RawDataBuilder& RawDataBuilder::AppendValue<std::string>(const std::string&, std::string);
extern template RawDataBuilder& RawDataBuilder::AppendValue<int64_t>(const std::string&, int64_t);
extern template RawDataBuilder& RawDataBuilder::AppendValue<uint64_t>(const std::string&, uint64_t);
} // namespace EventRaw
} // namespace HiviewDFX
} // namespace OHOS

#endif // BASE_EVENT_RAW_ENCODE_INCLUDE_RAW_DATA_BUILDER_H
