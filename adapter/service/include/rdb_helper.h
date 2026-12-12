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

#ifndef HIVIEW_SMALL_RDB_HELPER_H
#define HIVIEW_SMALL_RDB_HELPER_H

/**
 * @brief small设备hiview的relational_store适配层（最小声明）。
 *
 * small设备(liteos_a)不装配relational_store部件（设计文档【2B】§358：
 * relational_store -> 改用文件存储）。standard平铺进hiview_lite的头文件
 * （daily_db_helper.h / restorable_db_store.h等）声明了
 * std::shared_ptr<NativeRdb::RdbStore>成员、继承RdbOpenCallback，
 * small侧相应cpp已改用JSON文件存储实现（不调用NativeRdb API）。
 * 本头文件提供RdbStoreConfig/RdbOpenCallback/RdbHelper最小声明，仅用于
 * 让standard头文件在small构建下可解析。small侧不创建/调用RDB实例。
 */

#include <memory>
#include <string>

namespace NativeRdb {
constexpr int E_OK = 0;

// RdbStore空类（原rdb_store.h内容内联）：仅作为shared_ptr成员/函数签名
// 的完整类型存在（析构需要完整类型），small侧不创建/调用RdbStore实例
class RdbStore {
};

// 前向声明：仅作为函数签名中的引用/指针参数出现，small不实例化
class ValuesBucket;
class AbsRdbPredicates;
class AbsSharedResultSet;
class Transaction;

enum class SecurityLevel {
    S1 = 1,
    S2 = 2,
    S3 = 3,
    S4 = 4,
};

class RdbStoreConfig {
public:
    explicit RdbStoreConfig(const std::string& path) : path_(path) {}
    void SetSecurityLevel(SecurityLevel securityLevel) { securityLevel_ = securityLevel; }

private:
    std::string path_;
    SecurityLevel securityLevel_ = SecurityLevel::S1;
};

class RdbOpenCallback {
public:
    RdbOpenCallback() = default;
    virtual ~RdbOpenCallback() = default;

    virtual int OnCreate(RdbStore& rdbStore) = 0;
    virtual int OnUpgrade(RdbStore& rdbStore, int oldVersion, int newVersion) = 0;
};

class RdbHelper {
public:
    static std::shared_ptr<RdbStore> GetRdbStore(const RdbStoreConfig& config, int version,
        RdbOpenCallback& openCallback, int& errCode)
    {
        errCode = E_OK;
        return nullptr;
    }
};
} // namespace NativeRdb

#endif // HIVIEW_SMALL_RDB_HELPER_H
