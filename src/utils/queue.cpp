#include "queue.hpp"
#include "av/video/types.hpp"
#include <mutex>
#include <utility>

namespace glimpse::utils {
template <typename T>
ConcurrentQueue<T>::ConcurrentQueue(int capacity) :
m_capacity(capacity)
{}

template <typename T>
bool ConcurrentQueue<T>::push(T item) {
    std::unique_lock<std::mutex> lock(m_mtx);
    m_push_cv.wait(lock, [this]() {
        return m_queue.size() < m_capacity || m_is_closed;
    });
    if (m_is_closed) return false;

    m_queue.push(std::move(item));
    m_pop_cv.notify_one();
    return true;
}

template <typename T>
std::optional<T> ConcurrentQueue<T>::pop() {
    std::unique_lock<std::mutex> lock(m_mtx);
    m_pop_cv.wait(lock, [this]() {
        return !m_queue.empty() || m_is_closed;
    });
    if (m_queue.empty()) return std::nullopt;

    T item = std::move(m_queue.front());
    m_queue.pop();
    m_push_cv.notify_one();
    return item; 
}

template <typename T>
std::optional<T> ConcurrentQueue<T>::try_pop() {
    std::lock_guard<std::mutex> lock(m_mtx);
    if (m_queue.empty()) return std::nullopt;
    auto item = std::move(m_queue.front());
    m_queue.pop();
    m_push_cv.notify_one();
    return item;
}

template <typename T>
void ConcurrentQueue<T>::close() {
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        m_is_closed = true;
    }
    m_push_cv.notify_all();
    m_pop_cv.notify_all();
}

template class ConcurrentQueue<glimpse::av::video::VideoFrame>;
} // namespace glimpse::utils
