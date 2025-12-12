#include "ThreadPool.h"

ThreadPool::ThreadPool(size_t threadCount)
    : running(true)
{
    workers.reserve(threadCount);

    for (size_t i = 0; i < threadCount; i++) {
        workers.emplace_back([this]() { this->workerLoop(); });
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::enqueue(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        tasks.push(task);
    }
    cv.notify_one();
}

void ThreadPool::shutdown() {
    running = false;
    cv.notify_all();

    for (auto &t : workers) {
        if (t.joinable())
            t.join();
    }
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> task;

        {
            std::unique_lock<std::mutex> lock(queueMutex);

            cv.wait(lock, [this]() {
                return !running || !tasks.empty();
            });

            if (!running && tasks.empty())
                return;

            task = tasks.front();
            tasks.pop();
        }

        task();
    }
}
