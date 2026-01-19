#include "ThreadPool.h"

#include <thread>
#include <stdexcept>
#include <iostream>

// 构造函数
ThreadPool::ThreadPool(size_t threadCount) 
    : m_running(false), m_stop(false) {
    // 如果未指定线程数，使用CPU核心数
    if (threadCount == 0) {
        threadCount = std::thread::hardware_concurrency();
        if (threadCount == 0) { // 如果无法获取CPU核心数，默认使用4个线程
            threadCount = 4;
        }
    }

    LOG_INFO("Creating ThreadPool with " + std::to_string(threadCount) + " threads");

    // 创建工作线程
    m_workers.reserve(threadCount);
    for (size_t i = 0; i < threadCount; ++i) {
        m_workers.emplace_back(&ThreadPool::workerThread, this);
    }

    m_running = true;
    LOG_INFO("ThreadPool created successfully");
}

// 析构函数
ThreadPool::~ThreadPool() {
    shutdown();
}

// 获取线程池大小
size_t ThreadPool::size() const {
    return m_workers.size();
}

// 获取当前队列中的任务数
size_t ThreadPool::taskQueueSize() const {
    std::unique_lock<std::mutex> lock(m_mutex);
    return m_tasks.size();
}

// 检查线程池是否正在运行
bool ThreadPool::isRunning() const {
    return m_running.load();
}

// 关闭线程池，等待所有任务完成
void ThreadPool::shutdown() {
    if (!m_running) {
        return;
    }

    LOG_INFO("Shutting down ThreadPool...");
    
    // 设置停止标志
    m_stop = true;
    m_running = false;

    // 唤醒所有工作线程
    m_condition.notify_all();

    // 等待所有线程完成
    for (auto& worker : m_workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    // 清空任务队列
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        std::queue<std::function<void()>> emptyQueue;
        std::swap(m_tasks, emptyQueue);
    }

    LOG_INFO("ThreadPool shut down successfully");
}

// 立即关闭线程池，丢弃队列中的任务
void ThreadPool::shutdownNow() {
    if (!m_running) {
        return;
    }

    LOG_INFO("Shutting down ThreadPool immediately...");
    
    // 设置停止标志
    m_stop = true;
    m_running = false;

    // 清空任务队列
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        std::queue<std::function<void()>> emptyQueue;
        std::swap(m_tasks, emptyQueue);
    }

    // 唤醒所有工作线程
    m_condition.notify_all();

    // 等待所有线程完成
    for (auto& worker : m_workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    LOG_INFO("ThreadPool shut down immediately");
}

// 工作线程函数
void ThreadPool::workerThread() {
    // 获取线程ID
    std::thread::id threadId = std::this_thread::get_id();
    LOG_DEBUG("Worker thread started, ID: " + std::to_string(std::hash<std::thread::id>{}(threadId)));

    while (true) {
        std::function<void()> task;

        {
            std::unique_lock<std::mutex> lock(m_mutex);

            // 等待任务或停止信号
            m_condition.wait(lock, [this]() {
                return m_stop || !m_tasks.empty();
            });

            // 如果线程池已停止且任务队列为空，退出线程
            if (m_stop && m_tasks.empty()) {
                break;
            }

            // 从队列中获取任务
            task = std::move(m_tasks.front());
            m_tasks.pop();
        }

        try {
            // 执行任务
            task();
        } catch (const std::exception& e) {
            LOG_ERROR("Exception in worker thread: " + std::string(e.what()));
        } catch (...) {
            LOG_ERROR("Unknown exception in worker thread");
        }
    }

    LOG_DEBUG("Worker thread exiting, ID: " + std::to_string(std::hash<std::thread::id>{}(threadId)));
}
