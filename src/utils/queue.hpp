#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>

namespace glimpse::utils {
template <typename T>
class ConcurrentQueue {
public:
    ConcurrentQueue<T>(int capacity);
    void push(T item);
    T pop();
    std::optional<T> try_pop();
private:
    int m_capacity; 
    std::queue<T> m_queue;
    std::mutex m_mtx;
    std::condition_variable m_push_cv;
    std::condition_variable m_pop_cv;
};
} // namespace glimpse::utils
