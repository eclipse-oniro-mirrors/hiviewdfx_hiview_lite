/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

/**
 * @file singleton.h
 *
 * @brief small设备适配：c_utils singleton.h 的轻量替代实现。
 *
 * small设备裁剪了 c_utils 依赖，但 standard hiview 的 base/core 层大量使用
 * Singleton/DelayedSingleton/DelayedRefSingleton 与对应 DECLARE 宏。
 * 本头文件提供与 c_utils 相同语义的模板实现（header-only），仅依赖标准库。
 * include 路径经 hiview_base_config 的 $hiview_root/small 注入。
 */
#ifndef HIVIEW_SMALL_SINGLETON_H
#define HIVIEW_SMALL_SINGLETON_H

#include "nocopyable.h"

#include <atomic>
#include <memory>
#include <mutex>

namespace OHOS {

/**
 * @brief Sets `MyClass` as a `DelayedSingleton`.
 */
#define DECLARE_DELAYED_SINGLETON(MyClass) \
public: \
    ~MyClass(); \
private: \
    friend DelayedSingleton<MyClass>; \
    MyClass();

/**
 * @brief Sets `MyClass` as a `DelayedRefSingleton`.
 */
#define DECLARE_DELAYED_REF_SINGLETON(MyClass) \
private: \
    friend DelayedRefSingleton<MyClass>; \
    ~MyClass(); \
    MyClass();

/**
 * @brief Sets `MyClass` as a `Singleton`.
 */
#define DECLARE_SINGLETON(MyClass) \
private: \
    friend Singleton<MyClass>; \
    MyClass& operator=(const MyClass&) = delete; \
    MyClass(const MyClass&) = delete; \
    MyClass(); \
    ~MyClass();

/**
 * @brief DelayedSingleton is a thread-safe, memory-safe lazy initialized
 * singleton (with smart pointer and lock).
 */
template<typename T>
class DelayedSingleton : public NoCopyable {
public:
    static std::shared_ptr<T> GetInstance();
    static void DestroyInstance();

private:
    static std::shared_ptr<T> instance_;
    static std::mutex mutex_;
};

template<typename T>
std::shared_ptr<T> DelayedSingleton<T>::instance_ = nullptr;

template<typename T>
std::mutex DelayedSingleton<T>::mutex_;

template<typename T>
std::shared_ptr<T> DelayedSingleton<T>::GetInstance()
{
    std::shared_ptr<T> ptr = atomic_load(&instance_);
    if (ptr != nullptr) {
        return ptr;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (atomic_load(&instance_) == nullptr) {
        std::shared_ptr<T> temp(new (std::nothrow) T);
        atomic_store(&instance_, temp);
    }

    return atomic_load(&instance_);
}

template<typename T>
void DelayedSingleton<T>::DestroyInstance()
{
    std::lock_guard<std::mutex> lock(mutex_);
    atomic_store(&instance_, std::shared_ptr<T>(nullptr));
}

/**
 * @brief DelayedRefSingleton is a thread-safe, lazy initialized
 * singleton (with ordinary pointer and lock).
 */
template<typename T>
class DelayedRefSingleton : public NoCopyable {
public:
    static T& GetInstance();

private:
    static T* instance_;
    static std::mutex mutex_;
};

template<typename T>
T* DelayedRefSingleton<T>::instance_ = nullptr;

template<typename T>
std::mutex DelayedRefSingleton<T>::mutex_;

template<typename T>
T& DelayedRefSingleton<T>::GetInstance()
{
    if (instance_ == nullptr) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (instance_ == nullptr) {
            instance_ = new T();
        }
    }

    return *instance_;
}

/**
 * @brief Singleton is a normally initialized singleton (without pointers and
 * locks).
 */
template<typename T>
class Singleton : public NoCopyable {
public:
    static T& GetInstance() { return instance_; }

private:
    static T instance_;
};

template<typename T>
T Singleton<T>::instance_;
} // namespace OHOS

#endif // HIVIEW_SMALL_SINGLETON_H
