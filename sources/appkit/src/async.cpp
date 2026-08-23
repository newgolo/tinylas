#include "appkit/async.h"
#include "appkit/strutil.h"
#include "appkit/tracer.h"

namespace appkit {
AsyncTaskQueue::AsyncTaskQueue(const std::string& name) : m_name(name) {}
AsyncTaskQueue::~AsyncTaskQueue() {
    m_runFlag.exchange(false);
    try {
        for (auto i = 0; i < m_workers; i++) {
            if (m_workFutures[i].valid()) {
                m_workFutures[i].get();
            }
        }
    } catch (const std::exception& e) {
        TRACE_ERR_CLASS("task queue error: %s!", e.what());
    }
}

bool AsyncTaskQueue::init(int workers) {
    if (m_runFlag.load()) {
        return true;
    }
    if (workers <= 0) {
        TRACE_ERR_CLASS("invalid worker nums: %d", workers);
        return false;
    }
    m_runFlag.store(true);
    for (auto i = 0; i < workers; ++i) {  // 创建工作线程
        auto future = std::async(std::launch::async, [this]() {
            if (m_name.empty()) {
                m_name = "ATaskQueue";
            }
            while (m_runFlag.load()) {
                auto task = getTask();
                if (task.second) {
                    task.second(task.first);
                    m_waitTasks.fetch_add(-1);
                }
            }
        });
        m_workFutures.push_back(std::move(future));
    }
    m_workers = workers;
    return true;
}

void AsyncTaskQueue::putTask(const AsyncTaskQueue::Task& task,
                             const std::string& name) {
    if (m_runFlag.load()) {
        {
            std::unique_lock<std::mutex> lock(m_cvMutex);
            m_taskQueue.emplace(
                std::pair<std::string, AsyncTaskQueue::Task>{name, task});
        }
        m_waitTasks.fetch_add(1);
        m_cond.notify_one();
    }
}

void AsyncTaskQueue::clear() {
    std::unique_lock<std::mutex> lock(m_cvMutex);
    while (!m_taskQueue.empty()) {
        m_taskQueue.pop();
    }
    m_waitTasks.store(0);
}

uint32 AsyncTaskQueue::size() { return m_waitTasks.load(); }

uint32 AsyncTaskQueue::idles() {
    auto tasks = m_waitTasks.load();
    if (tasks >= m_workers) {
        return 0;
    }
    return m_workers - tasks;
}

std::pair<std::string, AsyncTaskQueue::Task> AsyncTaskQueue::getTask() {
    std::pair<std::string, AsyncTaskQueue::Task> task("", nullptr);
    std::unique_lock<std::mutex> lock(m_cvMutex);
    // wait_for在超时并且predic值为false时返回false,其他情况下返回true
    if (!m_cond.wait_for(lock, std::chrono::milliseconds(10),
                         [&] { return m_taskQueue.size() != 0; })) {
        return task;
    }
    if (m_taskQueue.size() != 0) {
        task = m_taskQueue.front();
        m_taskQueue.pop();
    }
    return task;
}

}  // namespace appkit
