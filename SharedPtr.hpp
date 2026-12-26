#pragma once

#include "UniquePtr.hpp"

#include <atomic>
#include <cstddef>
#include <utility>

template <typename T>
class SharedPtr {
private:
    struct ControlBlock {
        T* ptr;
        std::atomic<std::size_t> owners{1};

        ~ControlBlock() {
            delete ptr;
        }
    };

public:
    SharedPtr() = default;

    explicit SharedPtr(T* ptr) : ptr_(ptr) {
        if (ptr_ != nullptr) {
            UniquePtr<T> guard(ptr_);
            control_ = new ControlBlock{ptr_};
            guard.release();
        }
    }

    ~SharedPtr() {
        reset();
    }

    SharedPtr(const SharedPtr& other) noexcept
        : ptr_(other.ptr_), control_(other.control_) {
        if (control_ != nullptr) {
            control_->owners.fetch_add(1);
        }
    }

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        SharedPtr copy(other);
        swap(copy);
        return *this;
    }

    SharedPtr(SharedPtr&& other) noexcept
        : ptr_(other.ptr_), control_(other.control_) {
        other.ptr_ = nullptr;
        other.control_ = nullptr;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        SharedPtr moved(std::move(other));
        swap(moved);
        return *this;
    }

    T* get() const noexcept {
        return ptr_;
    }

    std::size_t use_count() const noexcept {
        return control_ == nullptr ? 0 : control_->owners.load();
    }

    void reset() noexcept {
        ControlBlock* old_control = control_;
        ptr_ = nullptr;
        control_ = nullptr;
        if (old_control != nullptr && old_control->owners.fetch_sub(1) == 1) {
            delete old_control;
        }
    }

    void swap(SharedPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(control_, other.control_);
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
    T* ptr_ = nullptr;
    ControlBlock* control_ = nullptr;
};
