#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>

namespace glimpse::utils {
template <typename T>
class ConcurrentQueue {
public:
    explicit ConcurrentQueue(int capacity);
    bool push(T item);
    std::optional<T> pop();
    std::optional<T> try_pop();
    void close();
private:
    int m_capacity; 
    bool m_is_closed = false;
    std::queue<T> m_queue;
    std::mutex m_mtx;
    std::condition_variable m_push_cv;
    std::condition_variable m_pop_cv;
};
} // namespace glimpse::utils
