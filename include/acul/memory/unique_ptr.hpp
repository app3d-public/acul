#pragma once

#include <acul/cstddef.hpp>
#include "alloc.hpp"
#include "../type_traits.hpp"
#include "../utility.hpp"

namespace acul
{
    template <typename T>
    struct default_delete
    {
        void operator()(T *p) const { release(p); }
    };

    template <typename T, typename D = default_delete<T>>
    class unique_ptr
    {
        template <typename U, typename Au, typename... Args>
        friend unique_ptr<U, Au> make_unique(Args &&...args);

        template <typename U, typename Au>
        friend class unique_ptr;

    public:
        using value_type = acul::conditional_t<is_array_v<T>, remove_extent_t<T>, T>;
        using pointer = value_type *;
        using size_type = size_t;

        unique_ptr(pointer ptr = nullptr) : _data(ptr) {}

        unique_ptr(nullptr_t) : _data(nullptr) {}

        unique_ptr(const unique_ptr &) = delete;
        unique_ptr &operator=(const unique_ptr &) = delete;

        unique_ptr(unique_ptr &&other) noexcept : _data(other._data) { other._data = nullptr; }

        template <typename U, typename Au>
        unique_ptr(unique_ptr<U, Au> &&other) noexcept : _data(other._data)
        {
            other._data = nullptr;
        }

        unique_ptr &operator=(nullptr_t) noexcept
        {
            reset();
            return *this;
        }

        unique_ptr &operator=(unique_ptr &&other) noexcept
        {
            if (this != &other)
            {
                _deleter(_data);
                _data = other._data;
                other._data = nullptr;
            }
            return *this;
        }

        ~unique_ptr() { reset(); }

        void reset(pointer ptr = nullptr) noexcept
        {
            if (_data != ptr)
            {
                _deleter(_data);
                _data = ptr;
            }
        }

        pointer release() noexcept
        {
            pointer result = _data;
            _data = nullptr;
            return result;
        }

        template <typename U = T>
        acul::enable_if_t<!acul::is_void_v<T>, U> &operator*()
        {
            return *_data;
        }

        template <typename U = T>
        acul::enable_if_t<!acul::is_void_v<T>, U> &operator*() const
        {
            return *_data;
        }

        pointer operator->() noexcept { return _data; }
        pointer operator->() const noexcept { return _data; }
        pointer get() noexcept { return _data; }
        pointer get() const noexcept { return _data; }
        explicit operator bool() const { return _data != nullptr; }

    private:
        pointer _data;
        D _deleter;
    };

    template <typename T, typename D = default_delete<T>, typename... Args>
    unique_ptr<T, D> make_unique(Args &&...args)
    {
        unique_ptr<T, D> result(alloc<T>(acul::forward<Args>(args)...));
        return result;
    }
} // namespace acul