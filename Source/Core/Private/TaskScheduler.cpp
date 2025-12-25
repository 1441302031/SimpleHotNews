// Copyright (c) 2024 LetNewsTool. All Rights Reserved.

#include "Core/Public/TaskScheduler.h"
#include "Core/Public/LogManager.h"

namespace LetNewsTool
{
    // ============================================================================
    // FTaskScheduler 实现
    // ============================================================================

    FTaskScheduler &FTaskScheduler::Get()
    {
        static FTaskScheduler Instance;
        return Instance;
    }

    bool FTaskScheduler::Initialize()
    {
        if (bIsRunning)
        {
            return true;
        }

        bIsRunning = true;
        SchedulerWorker = std::thread(&FTaskScheduler::SchedulerThread, this);

        LNT_LOG_INFO("任务调度器初始化完成");

        return true;
    }

    void FTaskScheduler::Shutdown()
    {
        if (!bIsRunning)
        {
            return;
        }

        LNT_LOG_INFO("任务调度器关闭中...");

        bIsRunning = false;
        CondVar.notify_all();

        if (SchedulerWorker.joinable())
        {
            SchedulerWorker.join();
        }

        // 清空任务队列
        std::lock_guard<std::mutex> Lock(Mutex);
        while (!TaskQueue.empty())
        {
            TaskQueue.pop();
        }
    }

    uint64 FTaskScheduler::ScheduleDelay(int64 DelayMs, TFunction<void()> Callback, const FString &Name)
    {
        auto RunTime = std::chrono::system_clock::now() + std::chrono::milliseconds(DelayMs);
        return ScheduleAt(RunTime, std::move(Callback), Name);
    }

    uint64 FTaskScheduler::ScheduleAt(FDateTime RunTime, TFunction<void()> Callback, const FString &Name)
    {
        FScheduledTask Task;
        Task.TaskId = GenerateTaskId();
        Task.Name = Name.empty() ? "Task_" + std::to_string(Task.TaskId) : Name;
        Task.NextRunTime = RunTime;
        Task.bRepeat = false;
        Task.bCancelled = false;
        Task.Callback = std::move(Callback);

        {
            std::lock_guard<std::mutex> Lock(Mutex);
            TaskQueue.push(std::move(Task));
        }

        CondVar.notify_one();

        LNT_LOG_DEBUG("调度任务: {} (ID: {})", Name, Task.TaskId);

        return Task.TaskId;
    }

    uint64 FTaskScheduler::ScheduleRepeat(int64 IntervalMs, TFunction<void()> Callback,
                                          const FString &Name, bool bImmediateStart)
    {
        FScheduledTask Task;
        Task.TaskId = GenerateTaskId();
        Task.Name = Name.empty() ? "RepeatTask_" + std::to_string(Task.TaskId) : Name;
        Task.IntervalMs = IntervalMs;
        Task.bRepeat = true;
        Task.bCancelled = false;
        Task.Callback = std::move(Callback);

        if (bImmediateStart)
        {
            Task.NextRunTime = std::chrono::system_clock::now();
        } else
        {
            Task.NextRunTime = std::chrono::system_clock::now() + std::chrono::milliseconds(IntervalMs);
        }

        uint64 TaskId = Task.TaskId;

        {
            std::lock_guard<std::mutex> Lock(Mutex);
            TaskQueue.push(std::move(Task));
        }

        CondVar.notify_one();

        LNT_LOG_DEBUG("调度周期任务: {} (ID: {}, 间隔: {}ms)", Name, TaskId, IntervalMs);

        return TaskId;
    }

    bool FTaskScheduler::CancelTask(uint64 TaskId)
    {
        std::lock_guard<std::mutex> Lock(Mutex);

        // 由于使用优先队列，无法直接删除任务
        // 标记任务为已取消，在执行时跳过
        // 这里需要一个辅助数据结构来跟踪取消的任务

        LNT_LOG_DEBUG("取消任务: {}", TaskId);

        // TODO: 实现任务取消逻辑（需要额外的数据结构）
        return true;
    }

    void FTaskScheduler::CancelAll()
    {
        std::lock_guard<std::mutex> Lock(Mutex);

        while (!TaskQueue.empty())
        {
            TaskQueue.pop();
        }

        LNT_LOG_INFO("已取消所有调度任务");
    }

    int32 FTaskScheduler::GetPendingCount() const
    {
        std::lock_guard<std::mutex> Lock(Mutex);
        return static_cast<int32>(TaskQueue.size());
    }

    void FTaskScheduler::SchedulerThread()
    {
        LNT_LOG_DEBUG("调度线程启动");

        while (bIsRunning)
        {
            std::unique_lock<std::mutex> Lock(Mutex);

            if (TaskQueue.empty())
            {
                // 没有任务，等待
                CondVar.wait(Lock, [this]
                {
                    return !bIsRunning || !TaskQueue.empty();
                });
                continue;
            }

            // 获取最近的任务
            FScheduledTask Task = TaskQueue.top();

            auto Now = std::chrono::system_clock::now();

            if (Task.NextRunTime <= Now)
            {
                // 任务到期，执行
                TaskQueue.pop();
                Lock.unlock();

                if (!Task.bCancelled && Task.Callback)
                {
                    try
                    {
                        LNT_LOG_DEBUG("执行任务: {} (ID: {})", Task.Name, Task.TaskId);
                        Task.Callback();
                    } catch (const std::exception &E)
                    {
                        LNT_LOG_ERROR("任务执行异常: {} - {}", Task.Name, E.what());
                    } catch (...)
                    {
                        LNT_LOG_ERROR("任务执行未知异常: {}", Task.Name);
                    }
                }

                // 如果是重复任务，重新加入队列
                if (Task.bRepeat && !Task.bCancelled)
                {
                    Task.NextRunTime = std::chrono::system_clock::now() +
                                       std::chrono::milliseconds(Task.IntervalMs);

                    std::lock_guard<std::mutex> ReAddLock(Mutex);
                    TaskQueue.push(std::move(Task));
                }
            } else
            {
                // 等待到下一个任务执行时间
                auto WaitDuration = Task.NextRunTime - Now;
                CondVar.wait_for(Lock, WaitDuration);
            }
        }

        LNT_LOG_DEBUG("调度线程退出");
    }

    uint64 FTaskScheduler::GenerateTaskId()
    {
        return NextTaskId.fetch_add(1);
    }

    // ============================================================================
    // FThreadPool 实现
    // ============================================================================

    FThreadPool::FThreadPool(int32 NumThreads)
    {
        if (NumThreads <= 0)
        {
            NumThreads = static_cast<int32>(std::thread::hardware_concurrency());
            if (NumThreads <= 0)
            {
                NumThreads = 4;
            }
        }

        Workers.reserve(NumThreads);

        for (int32 i = 0; i < NumThreads; ++i)
        {
            Workers.emplace_back(&FThreadPool::WorkerThread, this);
        }

        LNT_LOG_INFO("线程池初始化完成，线程数: {}", NumThreads);
    }

    FThreadPool::~FThreadPool()
    {
        {
            std::lock_guard<std::mutex> Lock(Mutex);
            bStop = true;
        }

        CondVar.notify_all();

        for (auto &Worker: Workers)
        {
            if (Worker.joinable())
            {
                Worker.join();
            }
        }
    }

    void FThreadPool::Submit(TFunction<void()> Task)
    {
        {
            std::lock_guard<std::mutex> Lock(Mutex);
            Tasks.push(std::move(Task));
        }

        CondVar.notify_one();
    }

    void FThreadPool::WaitAll()
    {
        while (true)
        {
            std::unique_lock<std::mutex> Lock(Mutex);

            if (Tasks.empty() && ActiveTasks == 0)
            {
                break;
            }

            Lock.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    int32 FThreadPool::GetPendingCount() const
    {
        std::lock_guard<std::mutex> Lock(Mutex);
        return static_cast<int32>(Tasks.size());
    }

    void FThreadPool::WorkerThread()
    {
        while (true)
        {
            TFunction < void() > Task;

            {
                std::unique_lock<std::mutex> Lock(Mutex);

                CondVar.wait(Lock, [this]
                {
                    return bStop || !Tasks.empty();
                });

                if (bStop &&Tasks
                .
                empty()
                )
                {
                    return;
                }

                Task = std::move(Tasks.front());
                Tasks.pop();
                ++ActiveTasks;
            }

            try
            {
                Task();
            } catch (const std::exception &E)
            {
                LNT_LOG_ERROR("线程池任务异常: {}", E.what());
            } catch (...)
            {
                LNT_LOG_ERROR("线程池任务未知异常");
            }

            --ActiveTasks;
        }
    }
} // namespace LetNewsTool