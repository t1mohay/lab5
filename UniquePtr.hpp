#pragma once

#include <memory>
#include <type_traits>
#include <utility>

namespace unique_ptr_detail {

template <typename D>
concept NonPointerDeleter = !std::is_pointer_v<D>;

template <typename D>
concept NothrowDefaultDeleter =
    NonPointerDeleter<D> && std::is_nothrow_default_constructible_v<D>;

} // namespace unique_ptr_detail

template <typename T, typename Deleter = std::default_delete<T>>
class UniquePtr {
public:
    UniquePtr()
        requires unique_ptr_detail::NonPointerDeleter<Deleter> = default;

    explicit UniquePtr(T* ptr) noexcept
        requires unique_ptr_detail::NothrowDefaultDeleter<Deleter>
        : ptr_(ptr) {}

    UniquePtr(T* ptr, Deleter deleter) noexcept
        : deleter_(std::move(deleter)), ptr_(ptr) {}

    ~UniquePtr() {
        reset();
    }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept
        : deleter_(std::move(other.deleter_)), ptr_(other.release()) {}

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            reset();
            deleter_ = std::move(other.deleter_);
            ptr_ = other.release();
        }
        return *this;
    }

    T* get() const noexcept {
        return ptr_;
    }

    T* release() noexcept {
        T* old_ptr = ptr_;
        ptr_ = nullptr;
        return old_ptr;
    }

    void reset(T* ptr = nullptr) noexcept {
        T* old_ptr = ptr_;
        ptr_ = ptr;
        if (old_ptr != nullptr) {
            deleter_(old_ptr);
        }
    }

    void swap(UniquePtr& other) noexcept {
        if (this == &other) {
            return;
        }
        using std::swap;
        swap(deleter_, other.deleter_);
        swap(ptr_, other.ptr_);
    }

    T& operator*() const noexcept {
        return *ptr_;
    }

    T* operator->() const noexcept {
        return ptr_;
    }

    explicit operator bool() const noexcept {
        return ptr_ != nullptr;
    }

private:
    Deleter deleter_{};
    T* ptr_ = nullptr;
};
