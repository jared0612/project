#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <memory>
#include <future>
#include "../logger/Logger.h"

class ThreadPool {
public:
    /**
     * @brief 构造函数
     * @param threadCount 线程数量，默认使用CPU核心数
     */
    explicit ThreadPool(size_t threadCount = 0);

    /**
     * @brief 析构函数，自动关闭线程池
     */
    ~ThreadPool();

    // 禁止拷贝和移动
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

    /**
     * @brief 提交任务到线程池
     * @tparam F 任务函数类型
     * @tparam Args 任务参数类型
     * @param func 任务函数
     * @param args 任务参数
     * @return std::future<typename std::result_of<F(Args...)>::type> 任务执行结果的future
     */
    template<typename F, typename... Args>
    auto submit(F&& func, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type>;

    /**
     * @brief 获取线程池大小
     * @return size_t 线程数量
     */
    size_t size() const;

    /**
     * @brief 获取当前队列中的任务数
     * @return size_t 队列中的任务数
     */
    size_t taskQueueSize() const;

    /**
     * @brief 检查线程池是否正在运行
     * @return bool 是否正在运行
     */
    bool isRunning() const;

    /**
     * @brief 关闭线程池，等待所有任务完成
     */
    void shutdown();

    /**
     * @brief 立即关闭线程池，丢弃队列中的任务
     */
    void shutdownNow();

private:
    /**
     * @brief 工作线程函数
     */
    void workerThread();

private:
    std::vector<std::thread> m_workers;          // 工作线程列表
    std::queue<std::function<void()>> m_tasks;    // 任务队列
    
    mutable std::mutex m_mutex;                   // 保护任务队列的互斥锁
    std::condition_variable m_condition;          // 任务条件变量
    
    std::atomic<bool> m_running;                  // 线程池运行状态
    std::atomic<bool> m_stop;                     // 停止标志
};

// 模板函数实现
template<typename F, typename... Args>
auto ThreadPool::submit(F&& func, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    using ReturnType = typename std::result_of<F(Args...)>::type;

    // 创建一个共享的任务包
    auto task = std::make_shared<std::packaged_task<ReturnType()>>(
        std::bind(std::forward<F>(func), std::forward<Args>(args)...)
    );

    std::future<ReturnType> res = task->get_future();

    {
        std::unique_lock<std::mutex> lock(m_mutex);

        // 如果线程池已经停止，不再接受新任务
        if (m_stop) {
            LOG_ERROR("Cannot submit task to stopped ThreadPool");
            throw std::runtime_error("Submit to stopped ThreadPool");
        }

        // 将任务添加到队列
        m_tasks.emplace([task]() {
            try {
                (*task)();
            } catch (const std::exception& e) {
                LOG_ERROR("Exception in thread pool task: " + std::string(e.what()));
            } catch (...) {
                LOG_ERROR("Unknown exception in thread pool task");
            }
        });
    }

    // 通知一个线程有新任务
    m_condition.notify_one();
    
    return res;
}

#endif // THREAD_POOL_H
