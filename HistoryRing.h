#pragma once

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

// Fixed-capacity circular history; logical index 0 is the oldest frame.
// setCapacity retains the newest min(old-size, new-capacity) samples.
template <typename T>
class HistoryRing {
public:
    void setCapacity(std::size_t capacity) {
        if (capacity == storage_.size()) return;
        std::vector<T> next(capacity);
        const auto n = std::min(size_, capacity);
        for (std::size_t i = 0; i < n; ++i)
            next[i] = std::move((*this)[size_ - n + i]);
        storage_ = std::move(next);
        head_ = 0;
        size_ = n;
    }
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    std::size_t capacity() const { return storage_.size(); }
    void clear() { head_ = size_ = 0; }
    T& operator[](std::size_t i) { return storage_[(head_ + i) % storage_.size()]; }
    const T& operator[](std::size_t i) const { return storage_[(head_ + i) % storage_.size()]; }
    T& at(std::size_t i) { if (i >= size_) throw std::out_of_range("HistoryRing"); return (*this)[i]; }
    const T& at(std::size_t i) const { if (i >= size_) throw std::out_of_range("HistoryRing"); return (*this)[i]; }
    T& front() { return at(0); }
    const T& front() const { return at(0); }
    T& back() { return at(size_ - 1); }
    const T& back() const { return at(size_ - 1); }
    void pop_front() { if (size_ > 0) { head_ = (head_ + 1) % storage_.size(); --size_; } }
    void truncate(std::size_t keep) { if (keep < size_) size_ = keep; }
    template<class U>
    void push_back(U&& value) {
        if (storage_.empty()) return;
        if (size_ < storage_.size()) {
            storage_[(head_ + size_) % storage_.size()] = std::forward<U>(value);
            ++size_;
        } else {
            storage_[head_] = std::forward<U>(value);
            head_ = (head_ + 1) % storage_.size();
        }
    }
private:
    std::vector<T> storage_;
    std::size_t head_ = 0;
    std::size_t size_ = 0;
};
