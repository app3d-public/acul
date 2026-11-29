#ifndef APP_ACUL_STD_VECTOR_H
#define APP_ACUL_STD_VECTOR_H

#include <acul/compile_attributes.h>
#include "exception/exception.hpp"
#include "iterator.hpp"
#include "memory/alloc.hpp"
#include "memory/utils.hpp"

namespace acul
{
    template <typename T, typename Alloc = mem_allocator<T>>
    class vector
    {
    public:
        using value_type = T;
        using reference = T &;
        using const_reference = const T &;
        using pointer = typename Alloc::pointer;
        using const_pointer = typename Alloc::const_pointer;
        using size_type = typename Alloc::size_type;

        using iterator = pointer_iterator<pointer>;
        using const_iterator = pointer_iterator<const_pointer>;
        using reverse_iterator = reverse_iterator<iterator>;
        using const_reverse_iterator = const acul::reverse_iterator<iterator>;

        vector() noexcept : _size(0), _capacity(0), _data(nullptr) {}

        inline explicit vector(size_type size) noexcept : _size(size), _capacity(size), _data(Alloc::allocate(size))
        {
            if constexpr (!is_trivially_constructible_v<value_type>)
                for (size_type i = 0; i < _size; ++i) Alloc::construct(_data + i);
        }

        inline vector(size_type size, const_reference value) noexcept
            : _size(size), _capacity(size), _data(Alloc::allocate(size))
        {
            for (size_type i = 0; i < _size; ++i)
                if constexpr (is_trivially_copyable_v<T>) _data[i] = value;
                else Alloc::construct(_data + i, value);
        }

        template <typename InputIt, enable_if_t<is_input_iterator<InputIt>::value, int> = 0>
        inline vector(InputIt first, InputIt last) : _size(0), _capacity(0), _data(nullptr)
        {
            for (; first != last; ++first) emplace_back(*first);
        }

        template <typename ForwardIt, enable_if_t<is_forward_iterator_based<ForwardIt>::value, int> = 0>
        vector(ForwardIt first, ForwardIt last)
            : _size(acul::distance(first, last)), _capacity(_size), _data(Alloc::allocate(_size))
        {
            if (_size > 0)
            {
                size_type i = 0;
                for (ForwardIt it = first; it != last; ++it, ++i)
                    if constexpr (is_trivially_constructible_v<value_type>) _data[i] = *it;
                    else Alloc::construct(_data + i, *it);
            }
        }

        ~vector() noexcept
        {
            if constexpr (!is_trivially_destructible_v<value_type>)
                for (size_type i = 0; i < _size; ++i) Alloc::destroy(_data + i);
            Alloc::deallocate(_data, _capacity);
            _data = nullptr;
        }

        inline vector(const vector &other) noexcept
            : _size(other._size), _capacity(other._size), _data(Alloc::allocate(_capacity))
        {
            if (_size > 0) copy_construct(other._data, other._data + _size, _data);
        }

        inline vector(vector &&other) noexcept : _size(other._size), _capacity(other._capacity), _data(other._data)
        {
            other._data = nullptr;
            other._size = 0;
            other._capacity = 0;
        }

        inline vector(initializer_list<value_type> ilist) : _size(ilist.size()), _capacity(ilist.size())
        {
            _data = Alloc::allocate(_size);
            acul::uninitialized_copy(ilist.begin(), ilist.end(), _data);
        }

        vector &operator=(initializer_list<value_type> ilist) noexcept
        {
            if (_capacity < ilist.size())
            {
                pointer new_data = Alloc::allocate(ilist.size());
                acul::uninitialized_copy(ilist.begin(), ilist.end(), new_data);
                clear();
                _data = new_data;
                _capacity = ilist.size();
            }
            else acul::copy(ilist.begin(), ilist.end(), _data);
            _size = ilist.size();
            return *this;
        }

        vector &operator=(const vector &other)
        {
            if (this == &other) return *this;
            reserve(other._size);
            clear();
            for (; _size < other._size; ++_size) Alloc::construct(_data + _size, other._data[_size]);
            return *this;
        }

        vector &operator=(vector &&other) noexcept
        {
            if (this != &other)
            {
                if constexpr (!is_trivially_destructible_v<value_type>)
                    for (size_type i = 0; i < _size; ++i) Alloc::destroy(_data + i);
                Alloc::deallocate(_data, _capacity);
                _data = other._data;
                _size = other._size;
                _capacity = other._capacity;
                other._data = nullptr;
                other._size = 0;
                other._capacity = 0;
            }
            return *this;
        }

        ACUL_FORCEINLINE reference operator[](size_type index) noexcept { return _data[index]; }

        ACUL_FORCEINLINE const_reference operator[](size_type index) const noexcept { return _data[index]; }

        bool operator==(const vector &other) const
        {
            if (_size != other._size) return false;
            for (size_type i = 0; i < _size; ++i)
                if (_data[i] != other._data[i]) return false;
            return true;
        }

        ACUL_FORCEINLINE reference at(size_type index)
        {
            if (index >= _size) throw out_of_range(_size, index);
            return _data[index];
        }

        ACUL_FORCEINLINE const_reference at(size_type index) const
        {
            if (index >= _size) throw out_of_range(_size, index);
            return _data[index];
        }

        ACUL_FORCEINLINE reference front() noexcept { return *_data; }

        ACUL_FORCEINLINE const_reference front() const noexcept { return *_data; }

        ACUL_FORCEINLINE reference back() { return _data[_size - 1]; }

        ACUL_FORCEINLINE const_reference back() const noexcept { return _data[_size - 1]; }

        ACUL_FORCEINLINE iterator begin() noexcept { return iterator(_data); }

        ACUL_FORCEINLINE const_iterator begin() const noexcept { return iterator(_data); }

        ACUL_FORCEINLINE const_iterator cbegin() const noexcept { return const_iterator(_data); }

        ACUL_FORCEINLINE reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }

        ACUL_FORCEINLINE const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }

        ACUL_FORCEINLINE const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(end()); }

        ACUL_FORCEINLINE iterator end() noexcept { return iterator(_data + _size); }

        ACUL_FORCEINLINE const_iterator end() const noexcept { return const_iterator(_data + _size); }

        ACUL_FORCEINLINE const_iterator cend() const noexcept { return const_iterator(_data + _size); }

        ACUL_FORCEINLINE reverse_iterator rend() noexcept { return reverse_iterator(begin()); }

        ACUL_FORCEINLINE const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }

        ACUL_FORCEINLINE bool empty() const noexcept { return _size == 0; }

        ACUL_FORCEINLINE size_type size() const noexcept { return _size; }

        ACUL_FORCEINLINE size_type max_size() const noexcept { return Alloc::max_size(); }

        ACUL_FORCEINLINE size_type capacity() const noexcept { return _capacity; }

        ACUL_FORCEINLINE const_pointer data() const noexcept { return _data; }
        ACUL_FORCEINLINE pointer data() noexcept { return _data; }

        inline void reserve(size_type new_capacity)
        {
            if (new_capacity <= _capacity) return;
            reallocate(new_capacity);
        }

        void resize(size_type new_size)
        {
            if (new_size > _capacity) reserve(acul::max(_capacity * 2, new_size));

            if constexpr (!is_trivially_constructible_v<value_type>)
            {
                if (new_size > _size)
                    for (size_type i = _size; i < new_size; ++i) Alloc::construct(_data + i);
                else
                    for (size_type i = new_size; i < _size; ++i) Alloc::destroy(_data + i);
            }
            _size = new_size;
        }

        void clear() noexcept
        {
            if constexpr (!is_trivially_destructible_v<value_type>)
                for (size_type i = 0; i < _size; ++i) Alloc::destroy(_data + i);
            _size = 0;
        }

        /**
         * Releases ownership of the internal data pointer without deallocating it.
         *
         * @return A pointer to the data that was managed by the vector.
         */
        inline pointer release() noexcept
        {
            pointer result = _data;
            _data = nullptr;
            _size = 0;
            _capacity = 0;
            return result;
        }

        inline void push_back(const_reference value) noexcept
        {
            if (_size == _capacity) reserve(get_growth_size(_capacity, _capacity + 1));
            if constexpr (is_trivially_copyable_v<value_type>) _data[_size] = value;
            else Alloc::construct(_data + _size, value);
            ++_size;
        }

        template <typename U>
        inline void push_back(U &&value)
        {
            if (_size == _capacity) reserve(get_growth_size(_capacity, _capacity + 1));
            if constexpr (is_trivially_move_assignable_v<value_type>) _data[_size] = acul::forward<U>(value);
            else Alloc::construct(_data + _size, acul::forward<U>(value));
            ++_size;
        }

        template <typename... Args>
        ACUL_FORCEINLINE void emplace_back(Args &&...args)
        {
            if (_size == _capacity) reserve(get_growth_size(_capacity, _capacity + 1));
            if constexpr (!is_trivially_constructible_v<value_type> || has_args<Args...>())
                Alloc::construct(_data + _size, acul::forward<Args>(args)...);
            ++_size;
        }

        ACUL_FORCEINLINE void pop_back() noexcept
        {
            if (_size == 0) return;
            Alloc::destroy(_data + _size - 1);
            --_size;
        }

        iterator erase(iterator pos);

        iterator erase(iterator first, iterator last);

        iterator insert(iterator pos, const_reference value);
        iterator insert(iterator pos, T &&value);

        template <typename InputIt>
        void insert(iterator pos, InputIt first, InputIt last);

        iterator insert(iterator pos, size_type count, const_reference value);

        template <typename InputIt, enable_if_t<is_input_iterator_based<InputIt>::value, int> = 0>
        void assign(InputIt first, InputIt last)
        {
            size_type new_size = acul::distance(first, last);
            if (new_size > _capacity)
            {
                pointer new_data = Alloc::allocate(new_size);
                acul::uninitialized_copy(first, last, new_data);
                clear();
                Alloc::deallocate(_data, _capacity);
                _data = new_data;
                _capacity = new_size;
            }
            else
            {
                if constexpr (!is_trivially_destructible<T>::value)
                    for (size_t i = new_size; i < _size; ++i) Alloc::destroy(_data + i);
                acul::copy(first, last, _data);
            }

            _size = new_size;
        }

        void assign(initializer_list<T> ilist) { *this = ilist; }

        void assign(size_type count, const_reference value)
        {
            if (count > _capacity)
            {
                pointer new_data = Alloc::allocate(count);
                acul::uninitialized_fill_n(new_data, count, value);
                clear();
                Alloc::deallocate(_data, _capacity);
                _data = new_data;
                _capacity = count;
            }
            else fill_n(_data, count, value);
            _size = count;
        }

        void swap(vector &other) noexcept
        {
            acul::swap(_data, other._data);
            acul::swap(_size, other._size);
            acul::swap(_capacity, other._capacity);
        }

    private:
        size_type _size;
        size_type _capacity;
        pointer _data;

        void reallocate(size_type new_capacity)
        {
            pointer new_data;
            if constexpr (is_trivially_copyable_v<T>)
            {
                new_data = Alloc::reallocate(_data, new_capacity);
                if (!new_data) throw bad_alloc(new_capacity);
            }
            else
            {
                new_data = Alloc::allocate(new_capacity);
                if (!new_data) throw bad_alloc(new_capacity);
                size_type built = 0;
                try
                {
                    for (; built < _size; ++built) Alloc::construct(new_data + built, move_if_noexcept(_data[built]));
                }
                catch (...)
                {
                    while (built) Alloc::destroy(new_data + --built);
                    Alloc::deallocate(new_data, new_capacity);
                    throw;
                }
                for (size_type i = 0; i < _size; ++i) Alloc::destroy(_data + i);
                Alloc::deallocate(_data, _capacity);
            }
            _data = new_data;
            _capacity = new_capacity;
        }

        template <typename Iter, typename Dest>
        void copy_construct(Iter start, Iter end, Dest dest)
        {
            if constexpr (is_trivially_copyable_v<T>)
            {
                if constexpr (!is_rvalue_reference_v<decltype(*start)>)
                    memcpy(dest, &(*start), (end - start) * sizeof(value_type));
                else
                    for (; start != end; ++start, ++dest) *dest = *start;
            }
            else
                for (; start != end; ++start, ++dest) Alloc::construct(dest, *start);
        }

        template <typename Dest>
        void copy_construct(Dest dest, size_type count, const_reference value)
        {
            if constexpr (is_trivially_copyable_v<T>)
                for (size_type i = 0; i < count; ++i) dest[i] = value;
            else
                for (size_type i = 0; i < count; ++i) Alloc::construct(dest + i, value);
        }

        template <typename Iter, typename Dest>
        void move_construct(Iter start, Iter end, Dest dest)
        {
            if constexpr (is_trivially_move_constructible_v<value_type>)
                memmove(dest, &(*start), (end - start) * sizeof(value_type));
            else
                for (; start != end; ++start, ++dest) Alloc::construct(dest, acul::move(*start));
        }

        template <typename Iter>
        void move_elements_backward(Iter start, Iter end, Iter destEnd)
        {
            if constexpr (is_trivially_move_constructible_v<value_type>)
                memmove(destEnd - (end - start), &(*start), (end - start) * sizeof(value_type));
            else
                while (end != start) Alloc::construct(--destEnd, acul::move(*--end));
        }
    };

    template <typename T, typename Alloc>
    typename vector<T, Alloc>::iterator vector<T, Alloc>::erase(iterator pos)
    {
        if (pos >= begin() && pos < end())
        {
            ptrdiff_t index = pos - begin();
            acul::move(_data + index + 1, _data + _size, _data + index);
            --_size;
            Alloc::destroy(_data + _size);
            return iterator(_data + index);
        }
        return end();
    }

    template <typename T, typename Alloc>
    typename vector<T, Alloc>::iterator vector<T, Alloc>::erase(iterator first, iterator last)
    {
        if (first >= begin() && last <= end() && first < last)
        {
            ptrdiff_t index = first - begin();
            ptrdiff_t count = last - first;
            acul::move(_data + index + count, _data + _size, _data + index);
            _size -= count;
            if constexpr (!is_trivially_destructible_v<value_type>)
                for (ptrdiff_t i = 0; i < count; ++i) Alloc::destroy(_data + _size + i);
            return iterator(_data + index);
        }
        return end();
    }

    template <typename T, typename Alloc>
    typename vector<T, Alloc>::iterator vector<T, Alloc>::insert(iterator pos, const_reference value)
    {
        if (pos < begin() || pos > end()) return end();
        ptrdiff_t index = pos - begin();

        if (_size == _capacity) reserve(_capacity == 0 ? 1 : _capacity * 2);
        if constexpr (is_trivially_move_constructible_v<value_type>)
            move_backward(_data + index, _data + _size, _data + _size + 1);
        else
        {
            for (size_type i = _size; i > static_cast<size_type>(index); --i)
            {
                Alloc::construct(_data + i, acul::move(_data[i - 1]));
                Alloc::destroy(_data + i - 1);
            }
        }

        if constexpr (is_trivially_copyable_v<T>) _data[index] = value;
        else Alloc::construct(_data + index, value);
        ++_size;
        return iterator(_data + index);
    }

    template <typename T, typename Alloc>
    typename vector<T, Alloc>::iterator vector<T, Alloc>::insert(iterator pos, T &&value)
    {
        if (pos < begin() || pos > end()) return end();
        const ptrdiff_t index = pos - begin();

        if (_size == _capacity) reserve(_capacity == 0 ? 1 : _capacity * 2);

        if constexpr (is_trivially_move_constructible_v<value_type>)
            move_backward(_data + index, _data + _size, _data + _size + 1);
        else
        {
            for (size_t i = _size; i > static_cast<size_t>(index); --i)
            {
                Alloc::construct(_data + i, acul::move(_data[i - 1]));
                Alloc::destroy(_data + i - 1);
            }
        }

        if constexpr (is_trivially_move_constructible_v<value_type>) _data[index] = acul::move(value);
        else Alloc::construct(_data + index, acul::move(value));
        ++_size;
        return iterator(_data + index);
    }

    template <typename T, typename Alloc>
    template <typename InputIt>
    void vector<T, Alloc>::insert(iterator pos, InputIt first, InputIt last)
    {
        size_type pos_index = pos - _data;
        size_type insert_count = acul::distance(first, last);

        if (_size + insert_count > _capacity)
        {
            size_type new_capacity = acul::max(_capacity * 2, _size + insert_count);
            pointer new_data = Alloc::allocate(new_capacity);
            if (!new_data) throw bad_alloc(new_capacity);

            move_construct(_data, _data + pos_index, new_data);
            copy_construct(first, last, new_data + pos_index);
            move_construct(_data + pos_index, _data + _size, new_data + pos_index + insert_count);

            Alloc::deallocate(_data, _capacity);

            _data = new_data;
            _capacity = new_capacity;
        }
        else
        {
            move_elements_backward(_data + pos_index, _data + _size, _data + _size + insert_count);
            copy_construct(first, last, _data + pos_index);
        }
        _size += insert_count;
    }

    template <typename T, typename A>
    typename vector<T, A>::iterator vector<T, A>::insert(iterator pos, size_type count, const_reference value)
    {
        if (pos < begin() || pos > end()) return end();
        const size_type index = pos - begin();

        if (_size + count > _capacity)
        {
            size_type new_capacity = acul::max(_capacity * 2, _size + count);
            pointer new_data = A::allocate(new_capacity);
            if (!new_data) throw bad_alloc(new_capacity);

            move_construct(_data, _data + index, new_data);
            copy_construct(new_data + index, count, value);
            move_construct(_data + index, _data + _size, new_data + index + count);

            A::deallocate(_data, _capacity);
            _data = new_data;
            _capacity = new_capacity;
        }
        else
        {
            move_elements_backward(_data + index, _data + _size, _data + _size + count);
            copy_construct(_data + index, count, value);
        }

        _size += count;
        return iterator(_data + index);
    }

} // namespace acul

#endif