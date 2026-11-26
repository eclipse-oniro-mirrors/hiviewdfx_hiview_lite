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

#ifndef HIVIEW_SMALL_FFRT_SHIM_H
#define HIVIEW_SMALL_FFRT_SHIM_H

/**
 * @brief small设备hiview的ffrt适配层。
 *
 * small设备(liteos_a)不装配ffrt部件，而hiview框架核心大量使用ffrt API
 * （设计文档【2B】§349：ffrt -> std::mutex + hiview EventLoop 替代）。
 * 本头文件提供ffrt API子集的等价实现，供small构建通过include路径命中：
 *  - ffrt::mutex                 -> std::mutex（BasicLockable语义完全一致）
 *  - ffrt::this_task::sleep_for  -> std::this_thread::sleep_for
 *  - ffrt::task_attr             -> 名称/qos no-op + delay记录
 *  - ffrt::submit / submit_h     -> 后台线程执行（含delay与取消）
 *  - ffrt::queue                 -> 串行队列（单worker线程 + 任务队列，对应ffrt_queue_serial）
 *  - ffrt C API子集（ffrt_queue_create/ffrt_queue_submit等，event_export使用）
 *
 * 仅small构建编译本目录（include_dirs优先命中），standard构建不受影响。
 */
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace ffrt {

using mutex = std::mutex;

enum qos {
    qos_background = 0,
    qos_user_initiated = 1,
    qos_default = 2,
    qos_utility = 3,
};

enum queue_priority {
    queue_priority_high = 0,
    queue_priority_normal = 1,
    queue_priority_low = 2,
};

enum queue_type {
    queue_serial = 0,
    queue_concurrent = 1,
};

namespace this_task {
inline void sleep_for(const std::chrono::duration<long long, std::micro>& duration)
{
    std::this_thread::sleep_for(duration);
}
} // namespace this_task

// 取消标志，供task_handle/cancel共享
using CancelFlag = std::atomic<bool>;

class task_handle {
public:
    task_handle() : canceled_(std::make_shared<CancelFlag>(false)) {}

    explicit task_handle(std::shared_ptr<CancelFlag> flag) : canceled_(std::move(flag)) {}

    // 返回0表示取消成功；ffrt语义：<0表示无任务可取消
    int cancel() const
    {
        if (canceled_ == nullptr) {
            return -1;
        }
        canceled_->store(true);
        return 0;
    }

    std::shared_ptr<CancelFlag> flag() const
    {
        return canceled_;
    }

private:
    std::shared_ptr<CancelFlag> canceled_;
};

class task_attr {
public:
    task_attr() = default;

    task_attr& name(const char* taskName)
    {
        return *this;
    }

    task_attr& qos(ffrt::qos qosValue)
    {
        return *this;
    }

    task_attr& delay(uint64_t delayUs)
    {
        delayUs_ = delayUs;
        return *this;
    }

    uint64_t GetDelayUs() const
    {
        return delayUs_;
    }

private:
    uint64_t delayUs_ = 0;
};

namespace internal {
struct QueueTask {
    std::function<void()> func;
    std::shared_ptr<CancelFlag> canceled;
};
} // namespace internal

// 串行队列：单worker线程按FIFO执行任务，等价于ffrt_queue_serial
class queue {
public:
    explicit queue(const char* name)
    {
        worker_ = std::thread([this] { WorkerLoop(); });
    }

    queue(const queue&) = delete;
    queue& operator=(const queue&) = delete;

    ~queue()
    {
        Stop();
    }

    void submit(std::function<void()> func, const task_attr& attr = {})
    {
        auto flag = std::make_shared<CancelFlag>(false);
        Push(attr.GetDelayUs(), internal::QueueTask { std::move(func), flag });
    }

    task_handle submit_h(std::function<void()> func, const task_attr& attr = {})
    {
        auto flag = std::make_shared<CancelFlag>(false);
        task_handle handle(flag);
        Push(attr.GetDelayUs(), internal::QueueTask { std::move(func), flag });
        return handle;
    }

    int cancel(const task_handle& handle)
    {
        return handle.cancel();
    }

    // 兼容event_dispatch_queue的Stop语义（析构时join）
    void Stop()
    {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            if (stopped_) {
                return;
            }
            stopped_ = true;
            cv_.notify_all();
        }
        if (worker_.joinable()) {
            worker_.join();
        }
    }

private:
    void Push(uint64_t delayUs, internal::QueueTask&& task)
    {
        // 延迟任务先按delay时间排序插入，保持队列近似时间有序
        auto expireAt = std::chrono::steady_clock::now() + std::chrono::microseconds(delayUs);
        std::lock_guard<std::mutex> lock(mtx_);
        if (stopped_) {
            return;
        }
        tasks_.push_back(std::make_pair(expireAt, std::move(task)));
        cv_.notify_one();
    }

    void WorkerLoop()
    {
        while (true) {
            internal::QueueTask task;
            {
                std::unique_lock<std::mutex> lock(mtx_);
                cv_.wait(lock, [this] { return stopped_ || !tasks_.empty(); });
                if (stopped_ && tasks_.empty()) {
                    return;
                }
                auto now = std::chrono::steady_clock::now();
                auto& front = tasks_.front();
                if (front.first > now) {
                    // 队首任务未到执行时间，等待到时间点（期间可被新任务或stop唤醒）
                    cv_.wait_until(lock, front.first);
                    if (stopped_ && tasks_.empty()) {
                        return;
                    }
                    if (tasks_.front().first > std::chrono::steady_clock::now()) {
                        continue;
                    }
                    front = std::move(tasks_.front());
                    tasks_.pop_front();
                    task = std::move(front.second);
                } else {
                    task = std::move(front.second);
                    tasks_.pop_front();
                }
            }
            if (task.canceled == nullptr || !task.canceled->load()) {
                task.func();
            }
        }
    }

    std::thread worker_;
    std::mutex mtx_;
    std::condition_variable cv_;
    // 队首为最早到期任务（delay=0即立即执行）
    std::deque<std::pair<std::chrono::steady_clock::time_point, internal::QueueTask>> tasks_;
    bool stopped_ = false;
};

// 全局submit：兼容 ffrt::submit(func, {}, {}, task_attr) 四参形式（func按值传入，兼容lvalue/rvalue）
inline task_handle submit(std::function<void()> func,
    std::initializer_list<void*> = {},
    std::initializer_list<void*> = {},
    const task_attr& attr = {})
{
    auto flag = std::make_shared<CancelFlag>(false);
    task_handle handle(flag);
    std::thread([func = std::move(func), attr, flag]() mutable {
        if (attr.GetDelayUs() > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds(attr.GetDelayUs()));
        }
        if (!flag->load()) {
            func();
        }
    }).detach();
    return handle;
}

// create_function_wrapper：把可调用对象包装为void*（堆对象），ffrt_queue_submit解包执行。
// 与standard ffrt一致用模板（接受lvalue/rvalue lambda、std::function等）
template <typename T>
inline void* create_function_wrapper(T&& func, int kind)
{
    return new std::function<void()>(std::forward<T>(func));
}

} // namespace ffrt

// standard ffrt 的 C API（类型/常量/函数）是全局顶层声明（ffrt_queue_* / ffrt_function_kind_*），
// small适配层同样放全局，供standard平铺代码（如trigger_export_engine.h的ffrt_queue_t成员）直接使用。
// 注意：不能放ffrt::内（否则全局代码无前缀调用会因ADL产生歧义）。
constexpr int ffrt_queue_serial = 0;
constexpr int ffrt_queue_concurrent = 1;
constexpr int ffrt_function_kind_queue = 0;
constexpr int ffrt_qos_background = 0;
constexpr int ffrt_qos_user_initiated = 1;
constexpr int ffrt_qos_default = 2;

using ffrt_queue_t = ffrt::queue*;
using ffrt_queue_attr_t = int;
using ffrt_task_attr_t = int;

inline int ffrt_queue_attr_init(ffrt_queue_attr_t* attr)
{
    if (attr != nullptr) {
        *attr = 0;
    }
    return 0;
}

inline ffrt_queue_t ffrt_queue_create(int type, const char* name, const ffrt_queue_attr_t* attr)
{
    return new ffrt::queue(name);
}

inline int ffrt_queue_destroy(ffrt_queue_t queue)
{
    if (queue != nullptr) {
        delete queue;
    }
    return 0;
}

inline int ffrt_task_attr_init(ffrt_task_attr_t* attr)
{
    if (attr != nullptr) {
        *attr = 0;
    }
    return 0;
}

inline int ffrt_task_attr_set_qos(ffrt_task_attr_t* attr, int qosValue)
{
    return 0;
}

inline int ffrt_queue_submit(ffrt_queue_t queue, void* funcWrapper, const ffrt_task_attr_t* attr)
{
    if (queue == nullptr || funcWrapper == nullptr) {
        return -1;
    }
    auto* func = static_cast<std::function<void()>*>(funcWrapper);
    queue->submit(std::move(*func));
    delete func;
    return 0;
}

#endif // HIVIEW_SMALL_FFRT_SHIM_H
