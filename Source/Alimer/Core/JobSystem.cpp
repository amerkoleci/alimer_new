// Copyright (c) Amer Koleci and Contributors.
// Licensed under the MIT License (MIT). See LICENSE in the repository root for more information.

#include "Alimer/Core/Assert.h"
#include "Alimer/Core/Log.h"
#include "Alimer/Core/Containers.h"
#include "Alimer/Core/JobSystem.h"
#include "Alimer/Core/BitOperations.h"
#include "Alimer/Core/OperatingSystem.h"
#include "Alimer/Math/Math.h"
#include <chrono>

#include <memory>
#include <algorithm>
#include <deque>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>

#if defined(_WIN32)
#include "Alimer/Platform/Win32/WindowsPlatform.h"
#include <intrin.h>
#elif ALIMER_PLATFORM_LINUX
#include <pthread.h>
#include <sys/resource.h>
#endif

#if defined(__APPLE__)
#include <sys/qos.h>
#endif

namespace Alimer::JobSystem
{
    struct alignas(64) Job
    {
        std::function<void(JobArgs)> task;
        Context* ctx;
        uint32 groupID;
        uint32 groupJobOffset;
        uint32 groupJobEnd;
        uint32 sharedMemorySize;

        inline uint32 Execute()
        {
            JobArgs args{};
            args.groupID = groupID;
            if (sharedMemorySize > 0)
            {
                static constexpr uint32 alignment = 64; // avx-512 alignment is assumed at max
                args.sharedMemory = alloca(sharedMemorySize + alignment); // overestimated alignment to not overwrite after allocation from the aligned pointer
                args.sharedMemory = (void*)BitOperations::Align((uint64)args.sharedMemory, (uint64)alignment);
            }
            else
            {
                args.sharedMemory = nullptr;
            }

            for (uint32 j = groupJobOffset; j < groupJobEnd; ++j)
            {
                args.jobIndex = j;
                args.groupIndex = j - groupJobOffset;
                args.isFirstJobInGroup = (j == groupJobOffset);
                args.isLastJobInGroup = (j == groupJobEnd - 1);
                task(args);
            }

            return ctx->counter.fetch_sub(1, std::memory_order_release); // returns context counter's previous value
        }
    };

    struct JobQueue final
    {
        std::deque<Job> queue;
        std::mutex locker;

        inline void push_back(const Job& item)
        {
            std::scoped_lock lock(locker);
            queue.push_back(item);
        }
        inline bool pop_front(Job& item)
        {
            std::scoped_lock lock(locker);
            if (queue.empty())
            {
                return false;
            }
            item = std::move(queue.front());
            queue.pop_front();
            return true;
        }
    };

    struct PriorityResources
    {
        uint32 numThreads = 0;
        Vector<std::thread> threads;
        std::unique_ptr<JobQueue[]> jobQueuePerThread;
        std::atomic<uint32> nextQueue{ 0 };
        std::condition_variable sleepingCondition; // for workers that are sleeping
        std::mutex sleepingMutex; // for workers that are sleeping
        uint32 wakeValue = 0; // bumped under sleepingMutex; a notify alone can be missed
        std::condition_variable waitingCondition; // for unblocking a Wait()
        std::mutex waitingMutex; // for unblocking a Wait()
        uint8 mod_lut[256] = {}; // lookup table from atomic uint8 -> threadID (avoiding modulo)

        constexpr uint8 constrain_queue_index(uint8_t idx) const
        {
            //idx = idx % numThreads;
            idx = mod_lut[idx]; // this has the modulo precomputed at Initialize()
            return idx;
        }

        inline uint8 next_queue_index()
        {
            uint8 idx = nextQueue.fetch_add(1, std::memory_order_relaxed);
            return constrain_queue_index(idx);
        }

        inline JobQueue& next_queue()
        {
            return jobQueuePerThread[next_queue_index()];
        }

        inline void wake_sleepers(bool notifyAll)
        {
            {
                std::scoped_lock lock(sleepingMutex);
                wakeValue++;
            }
            if (notifyAll)
                sleepingCondition.notify_all();
            else
                sleepingCondition.notify_one();
        }

        // Start working on a job queue
        //	After the job queue is finished, it can switch to an other queue and steal jobs from there
        inline void work(uint32 startingQueue)
        {
            Job job;
            for (uint32 i = 0; i < numThreads; ++i)
            {
                JobQueue& job_queue = jobQueuePerThread[constrain_queue_index(startingQueue)];
                while (job_queue.pop_front(job))
                {
                    uint32 progress_before = job.Execute();
                    if (progress_before == 1)
                    {
                        // This is likely the last job because the counter was 1 before it was decremented in execute()
                        //	So wake up the waiting threads here
                        std::unique_lock<std::mutex> lock(waitingMutex);
                        waitingCondition.notify_all();
                    }
                }
                startingQueue++; // go to next queue
            }
        }
    };

    // This structure is responsible to stop worker thread loops.
    // Once this is destroyed, worker threads will be woken up and end their loops.
    struct InternalState final
    {
        uint32 numCores = 0;
        PriorityResources resources[int(Priority::Count)];
        std::atomic_bool alive{ true };

        void Shutdown()
        {
            if (IsShuttingDown())
                return;

            alive.store(false); // indicate that new jobs cannot be started from this point
            std::atomic_bool wake_loop{ true };
            std::thread waker([&]
            {
                while (wake_loop.load())
                {
                    for (auto& x : resources)
                    {
                        x.wake_sleepers(true); // wakes up sleeping worker threads
                    }
                }
            });
            for (auto& x : resources)
            {
                for (auto& thread : x.threads)
                {
                    thread.join();
                }
            }
            wake_loop.store(false);
            waker.join();
            for (auto& x : resources)
            {
                x.jobQueuePerThread.reset();
                x.threads.clear();
                x.numThreads = 0;
            }
            numCores = 0;
        }

        ~InternalState()
        {
            Shutdown();
        }

    } static internal_state;

    void Initialize(uint32 maxThreadCount)
    {
        if (internal_state.numCores > 0)
            return;

        maxThreadCount = std::max(1u, maxThreadCount);

        // Retrieve the number of hardware threads in this system:
        internal_state.numCores = OperatingSystem::GetNumLogicalCPUs();

        for (int prio = 0; prio < int(Priority::Count); ++prio)
        {
            const Priority priority = (Priority)prio;
            PriorityResources& res = internal_state.resources[prio];

            // Calculate the actual number of worker threads we want:
            switch (priority)
            {
                case Priority::High:
                    res.numThreads = internal_state.numCores - 1; // -1 for main thread
                    break;
                case Priority::Low:
                    res.numThreads = internal_state.numCores - 2; // -1 for main thread, -1 for streaming
                    break;
                case Priority::Streaming:
                    res.numThreads = 1;
                    break;
                default:
                    ALIMER_ASSERT_FAIL("Invalid priority");
                    break;
            }
            res.numThreads = Clamp(res.numThreads, 1u, maxThreadCount);
            res.jobQueuePerThread.reset(new JobQueue[res.numThreads]);
            res.threads.reserve(res.numThreads);

            // Precompute lookup table of modulos to avoid divs at runtime:
            for (uint32_t i = 0; i < ALIMER_STATIC_ARRAY_SIZE(res.mod_lut); ++i)
            {
                res.mod_lut[i] = i % res.numThreads;
            }

            for (uint32_t threadID = 0; threadID < res.numThreads; ++threadID)
            {
                std::thread& worker = res.threads.emplace_back([threadID, priority, &res] {

#if defined(__FREEBSD__)
                    // TODO: FreeBSD's setpriority is incompatible with the expected Linux non-standard behavior
#elif ALIMER_PLATFORM_LINUX

                    // from the sched(2) manpage:
                    // In the current [Linux 2.6.23+] implementation, each unit of
                    // difference in the nice values of two processes results in a
                    // factor of 1.25 in the degree to which the scheduler favors
                    // the higher priority process.
                    //
                    // so 3 would mean that other (prio 0) threads are around twice as important

                    switch (priority) {
                        case Priority::Low:
                            if (setpriority(PRIO_PROCESS, 0, 3) != 0)
                            {
                                perror("setpriority");
                            }
                            break;
                        case Priority::Streaming:
                            if (setpriority(PRIO_PROCESS, 0, 2) != 0)
                            {
                                perror("setpriority");
                            }
                            break;
                        case Priority::High:
                            // nothing to do
                            break;
                        default:
                            assert(0);
                    }
#elif defined(__APPLE__)
                    switch (priority)
                    {
                        case Priority::High:
                            pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
                            break;
                        case Priority::Low:
                            pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
                            break;
                        case Priority::Streaming:
                            pthread_set_qos_class_self_np(QOS_CLASS_BACKGROUND, 0);
                            break;
                        default:
                            assert(0);
                    }
#endif

                    uint32_t seenValue = 0;
                    while (internal_state.alive.load(std::memory_order_acquire))
                    {
                        res.work(threadID);

                        // finished with jobs, put to sleep
                        std::unique_lock<std::mutex> lock(res.sleepingMutex);
                        res.sleepingCondition.wait(lock, [&res, &seenValue] {
                            return res.wakeValue != seenValue;
                            });
                        seenValue = res.wakeValue;
                    }
                });

                auto handle = worker.native_handle();

                int core = threadID + 1; // put threads on increasing cores starting from 2nd
                if (priority == Priority::Streaming)
                {
                    // Put streaming to last core:
                    core = internal_state.numCores - 1 - threadID;
                }

#ifdef _WIN32
                // Do Windows-specific thread setup:

                // Put each thread on to dedicated core.
                if (core >= 0 && core < sizeof(DWORD_PTR) * 8)
                {
                    DWORD_PTR affinityMask = DWORD_PTR(1) << core;
                    DWORD_PTR affinity_result = SetThreadAffinityMask(handle, affinityMask);
                    ALIMER_ASSERT(affinity_result > 0);
                }

                if (priority == Priority::High)
                {
                    BOOL priority_result = SetThreadPriority(handle, THREAD_PRIORITY_NORMAL);
                    ALIMER_ASSERT(priority_result != 0);

                    std::wstring wthreadname = L"wi::job_" + std::to_wstring(threadID);
                    HRESULT hr = SetThreadDescription(handle, wthreadname.c_str());
                    ALIMER_ASSERT(SUCCEEDED(hr));
                }
                else if (priority == Priority::Low)
                {
                    BOOL priority_result = SetThreadPriority(handle, THREAD_PRIORITY_LOWEST);
                    ALIMER_ASSERT(priority_result != 0);

                    std::wstring wthreadname = L"wi::job_lo_" + std::to_wstring(threadID);
                    HRESULT hr = SetThreadDescription(handle, wthreadname.c_str());
                    ALIMER_ASSERT(SUCCEEDED(hr));
                }
                else if (priority == Priority::Streaming)
                {
                    BOOL priority_result = SetThreadPriority(handle, THREAD_PRIORITY_BELOW_NORMAL);
                    ALIMER_ASSERT(priority_result != 0);

                    std::wstring wthreadname = L"wi::job_st_" + std::to_wstring(threadID);
                    HRESULT hr = SetThreadDescription(handle, wthreadname.c_str());
                    ALIMER_ASSERT(SUCCEEDED(hr));
                }

#elif ALIMER_PLATFORM_LINUX
#define handle_error_en(en, msg) \
			   do { errno = en; perror(msg); } while (0)

                int ret;
                cpu_set_t cpuset;
                CPU_ZERO(&cpuset);
                size_t cpusetsize = sizeof(cpuset);

                CPU_SET(core, &cpuset);
                ret = pthread_setaffinity_np(handle, cpusetsize, &cpuset);
                if (ret != 0)
                    handle_error_en(ret, std::string(" pthread_setaffinity_np[" + std::to_string(threadID) + ']').c_str());


                if (priority == Priority::High)
                {
                    std::string thread_name = "wi::job_" + std::to_string(threadID);
                    ret = pthread_setname_np(handle, thread_name.c_str());
                    if (ret != 0)
                        handle_error_en(ret, std::string(" pthread_setname_np[" + std::to_string(threadID) + ']').c_str());
                }
                else if (priority == Priority::Low)
                {
                    std::string thread_name = "wi::job_lo_" + std::to_string(threadID);
                    ret = pthread_setname_np(handle, thread_name.c_str());
                    if (ret != 0)
                        handle_error_en(ret, std::string(" pthread_setname_np[" + std::to_string(threadID) + ']').c_str());
                    // priority is set in the worker function
                }
                else if (priority == Priority::Streaming)
                {
                    std::string thread_name = "wi::job_st_" + std::to_string(threadID);
                    ret = pthread_setname_np(handle, thread_name.c_str());
                    if (ret != 0)
                        handle_error_en(ret, std::string(" pthread_setname_np[" + std::to_string(threadID) + ']').c_str());
                    // priority is set in the worker function
                }

#undef handle_error_en
#endif // _WIN32
            }
        }

        //double elapsedMilliseconds = elapsed_seconds() * 1000.0;

        LOGI("JobSystem: Initialized with {} cores in {} ms\n\tHigh priority threads: {}\n\tLow priority threads: {}\n\tStreaming threads: {}",
            internal_state.numCores,
            0, //timer.elapsed(),
            GetThreadCount(Priority::High),
            GetThreadCount(Priority::Low),
            GetThreadCount(Priority::Streaming)
        );

        std::atexit(Shutdown);
    }

    void Shutdown()
    {
        internal_state.Shutdown();
    }

    bool IsShuttingDown()
    {
        return internal_state.alive.load(std::memory_order_relaxed) == false;
    }

    uint32_t GetThreadCount(Priority priority)
    {
        return internal_state.resources[ecast(priority)].numThreads;
    }

    void Execute(Context& ctx, const std::function<void(JobArgs)>& task)
    {
        PriorityResources& res = internal_state.resources[int(ctx.priority)];

        // Context state is updated:
        ctx.counter.fetch_add(1, std::memory_order_relaxed);

        Job job;
        job.ctx = &ctx;
        job.task = task;
        job.groupID = 0;
        job.groupJobOffset = 0;
        job.groupJobEnd = 1;
        job.sharedMemorySize = 0;

        if (res.numThreads < 1)
        {
            // If job system is not yet initialized, job will be executed immediately here instead of thread:
            job.Execute();
            return;
        }

        res.next_queue().push_back(job);
        res.wake_sleepers(false);
    }

    void Dispatch(Context& ctx, uint32_t jobCount, uint32_t groupSize, const std::function<void(JobArgs)>& task, size_t sharedMemorySize)
    {
        if (jobCount == 0 || groupSize == 0)
        {
            return;
        }
        PriorityResources& res = internal_state.resources[ecast(ctx.priority)];

        const uint32_t groupCount = DispatchGroupCount(jobCount, groupSize);

        // Context state is updated:
        ctx.counter.fetch_add(groupCount, std::memory_order_relaxed);

        Job job;
        job.ctx = &ctx;
        job.task = task;
        job.sharedMemorySize = (uint32_t)sharedMemorySize;

        for (uint32_t groupID = 0; groupID < groupCount; ++groupID)
        {
            // For each group, generate one real job:
            job.groupID = groupID;
            job.groupJobOffset = groupID * groupSize;
            job.groupJobEnd = std::min(job.groupJobOffset + groupSize, jobCount);

            if (res.numThreads < 1)
            {
                // If job system is not yet initialized, job will be executed immediately here instead of thread:
                job.Execute();
            }
            else
            {
                res.next_queue().push_back(job);
            }
        }

        if (res.numThreads > 0)
        {
            res.wake_sleepers(true);
        }
    }

    uint32_t DispatchGroupCount(uint32_t jobCount, uint32_t groupSize)
    {
        // Calculate the amount of job groups to dispatch (overestimate, or "ceil"):
        return (jobCount + groupSize - 1) / groupSize;
    }

    bool IsBusy(const Context& ctx)
    {
        // Whenever the context label is greater than zero, it means that there is still work that needs to be done
        return ctx.counter.load(std::memory_order_acquire) > 0;
    }

    void Wait(const Context& ctx)
    {
        if (IsBusy(ctx))
        {
            PriorityResources& res = internal_state.resources[int(ctx.priority)];

            // Wake any threads that might be sleeping:
            res.wake_sleepers(true);

            // work() will pick up any jobs that are on standby and execute them on this thread:
            res.work(res.next_queue_index());

            while (IsBusy(ctx))
            {
                // If we are here, then there are still remaining jobs that work() couldn't pick up.
                //	The thread enters a sleep until the !IsBusy() waitCondition is signaled
                std::unique_lock<std::mutex> lock(res.waitingMutex);
                if (IsBusy(ctx)) // check after locking, to not enter wait when it was completed after lock
                {
                    res.waitingCondition.wait(lock, [&ctx] { return !IsBusy(ctx); });
                }
            }
        }
    }

    uint32_t GetRemainingJobCount(const Context& ctx)
    {
        return ctx.counter.load(std::memory_order_relaxed);
    }
}
