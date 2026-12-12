/*
 * Copyright (c) 2021-2024 Huawei Device Co., Ltd.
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
#include "event_dispatch_queue.h"

#include "hiview_event_report.h"
#include "hiview_logger.h"
#include "plugin.h"
#include "time_util.h"

namespace OHOS {
namespace HiviewDFX {
DEFINE_LOG_TAG("HiView-EventDispatchQueue");
EventDispatchQueue::EventDispatchQueue(const std::string& name, Event::ManageType type, HiviewContext* context)
    : isRunning_(false), threadName_(name), type_(type), context_(context)
{}

EventDispatchQueue::~EventDispatchQueue()
{
    Stop();
}

void EventDispatchQueue::ProcessUnorderedEvent(const Event& event)
{
    auto listeners = context_->GetListenerInfo(event.messageType_, event.eventName_, event.domain_);
    for (auto& listener : listeners) {
        auto ptr = listener.lock();
        auto timePtr = std::make_shared<uint64_t>(0);
        {
            TimeUtil::TimeCalculator tc(timePtr);
            if (ptr == nullptr) {
                continue;
            }
            ptr->OnUnorderedEvent(event);
        }
        HiviewEventReport::UpdatePluginStats(ptr->GetListenerName(), event.eventName_, *timePtr);
    }
}

void EventDispatchQueue::Stop()
{
    std::thread workerToJoin;
    {
        std::unique_lock<std::mutex> lock(mutexLock_);
        if (!isRunning_) {
            return;
        }
        isRunning_ = false;
        cv_.notify_all();
        workerToJoin = std::move(worker_);
    }
    // 排水语义：worker将剩余任务执行完毕后退出（与原串行队列行为一致）
    if (workerToJoin.joinable()) {
        workerToJoin.join();
    }
}

void EventDispatchQueue::Start()
{
    std::unique_lock<std::mutex> lock(mutexLock_);
    if (isRunning_) {
        return;
    }
    isRunning_ = true;
    worker_ = std::thread([this] { WorkerLoop(); });
}

void EventDispatchQueue::WorkerLoop()
{
    std::function<void()> task;
    while (true) {
        {
            std::unique_lock<std::mutex> lock(mutexLock_);
            cv_.wait(lock, [this] { return !isRunning_ || !tasks_.empty(); });
            if (tasks_.empty()) {
                return;
            }
            task = std::move(tasks_.front());
            tasks_.pop_front();
        }
        task();
    }
}

void EventDispatchQueue::Enqueue(std::shared_ptr<Event> event)
{
    if (event == nullptr) {
        HIVIEW_LOGW("event is null");
        return;
    }

    std::unique_lock<std::mutex> lock(mutexLock_);
    if (!isRunning_) {
        HIVIEW_LOGW("queue is stopped");
        return;
    }
    if (context_ == nullptr) {
        HIVIEW_LOGW("context is null");
        return;
    }

    auto queuePtr = shared_from_this();
    tasks_.push_back([event, queuePtr] {
        if (queuePtr->type_ == Event::ManageType::UNORDERED) {
            queuePtr->ProcessUnorderedEvent(*(event.get()));
        } else {
            HIVIEW_LOGW("invalid type=%{public}d of queue", queuePtr->type_);
        }
    });
    cv_.notify_one();
}
} // namespace HiviewDFX
} // namespace OHOS