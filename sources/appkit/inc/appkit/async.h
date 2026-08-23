#pragma once
#include <atomic>
#include <condition_variable>
#include <future>
#include <memory>
#include <queue>
#include <string>
#include <utility>
#include <vector>

#include "appkit/basetype.h"
#include "appkit/strutil.h"

namespace appkit {
/**
 * @brief 异步任务队列(线程池)
 */
class AsyncTaskQueue {
    DECL_CLASSMETA(AsyncTaskQueue)
    using Ptr = std::shared_ptr<AsyncTaskQueue>;
    using Task = std::function<void(const std::string&)>;

public:
    explicit AsyncTaskQueue(const std::string& name = "");
    virtual ~AsyncTaskQueue();
    /**
     * @brief 初始化任务队列
     * @param workers 线程数
     * @param param 线程属性
     */
    bool init(int workers = 1);
    /**
     * @brief 放置任务到任务队列中
     * @param task 任务
     * @param name 任务名称
     */
    void putTask(const Task& task, const std::string& name = "");
    /**
     * @brief 清除所有任务
     */
    void clear();
    /**
     * @brief 获取当前队列任务个数(未执行完成的任务数)
     * @return uint32
     */
    uint32 size();

    /**
     * @brief 总线程数
     * @return uint32
     */
    uint32 workers() { return m_workers; }
    /**
     * @brief 空闲线程数
     * @return uint32
     */
    uint32 idles();

private:
    std::pair<std::string, Task> getTask();

private:
    std::string m_name{""};
    int m_workers{0};
    std::atomic<int> m_waitTasks{0};
    std::atomic<bool> m_runFlag{false};
    std::queue<std::pair<std::string, Task>> m_taskQueue;
    std::vector<std::future<void>> m_workFutures;
    std::condition_variable m_cond;
    std::mutex m_cvMutex;
};
}  // namespace appkit
