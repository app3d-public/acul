#pragma once

#include <acul/type_traits.hpp>
#include "bit.hpp"
#include "list.hpp"
#include "string/string.hpp"
#include "utility.hpp"
#include "vector.hpp"

namespace acul
{
    namespace detail
    {
        template <typename T>
        inline T bswap_scalar(T value)
        {
            if constexpr (acul::is_enum<T>::value)
            {
                using U = typename acul::underlying_type<T>::type;
                U raw = static_cast<U>(value);
                if constexpr (sizeof(U) == 2) raw = static_cast<U>(ACUL_BSWAP_16(raw));
                else if constexpr (sizeof(U) == 4) raw = static_cast<U>(ACUL_BSWAP_32(raw));
                else if constexpr (sizeof(U) == 8) raw = static_cast<U>(ACUL_BSWAP_64(raw));
                return static_cast<T>(raw);
            }
            else if constexpr (acul::is_integral<T>::value && !acul::is_same<T, bool>::value)
            {
                using U = typename acul::make_unsigned<T>::type;
                U raw = static_cast<U>(value);
                if constexpr (sizeof(U) == 2) raw = static_cast<U>(ACUL_BSWAP_16(raw));
                else if constexpr (sizeof(U) == 4) raw = static_cast<U>(ACUL_BSWAP_32(raw));
                else if constexpr (sizeof(U) == 8) raw = static_cast<U>(ACUL_BSWAP_64(raw));
                return static_cast<T>(raw);
            }
            else if constexpr (acul::is_floating_point<T>::value)
            {
                if constexpr (sizeof(T) == 4)
                {
                    u32 raw;
                    memcpy(&raw, &value, sizeof(raw));
                    raw = ACUL_BSWAP_32(raw);
                    memcpy(&value, &raw, sizeof(value));
                }
                else if constexpr (sizeof(T) == 8)
                {
                    u64 raw;
                    memcpy(&raw, &value, sizeof(raw));
                    raw = ACUL_BSWAP_64(raw);
                    memcpy(&value, &raw, sizeof(value));
                }
                return value;
            }
            else return value;
        }

        template <typename T>
        inline T swap_endian_scalar(T value)
        {
#ifdef ACUL_WORDS_BIGENDIAN
            if constexpr (acul::is_integral<T>::value || acul::is_floating_point<T>::value || acul::is_enum<T>::value)
                return bswap_scalar(value);
#endif
            return value;
        }
    } // namespace detail

    /**
     * @brief Utility class for binary stream manipulation.
     *
     * The `bin_stream` class provides a way to read and write binary data to and from a stream.
     * The stream is based by a `Array<char>`, enabling dynamic resizing and efficient
     * random access. It's suitable for serializing and deserializing complex data structures
     * in binary format.
     */
    class bin_stream
    {
    public:
        using value_type = char;
        using pointer = char *;
        using const_pointer = const char *;
        using reference = char &;
        using const_reference = const char &;
        using size_type = size_t;
        using ss_type = u32;
        using iterator = vector<char>::iterator;
        using const_iterator = vector<char>::const_iterator;

        bin_stream() : _pos(0) {}

        bin_stream(const_pointer data, size_type len) : _pos(0)
        {
            if (len != 0u) _data.assign(data, data + len);
        }

        /**
         * @brief Constructor that initializes the stream with provided data.
         *
         * @param data Binary data to initialize the stream with.
         */
        explicit bin_stream(vector<value_type> &&data) : _data(acul::move(data)), _pos(0) {}

        void reserve(size_type n) { _data.reserve(n); }

        /**
         * @brief Writes a value of type T to the stream.
         *
         * @tparam T Type of the value to write.
         * @param val Value to write.
         * @return Reference to the stream to support chained calls.
         */
        template <typename T>
        bin_stream &write(const T &val)
        {
            static_assert(acul::is_standard_layout<T>::value);
            T tmp = detail::swap_endian_scalar(val);
            const_pointer byte_data = reinterpret_cast<const_pointer>(&tmp);
            _data.insert(_data.end(), byte_data, byte_data + sizeof(tmp));
            return *this;
        }

        template <typename T>
        bin_stream &write(T *val)
        {
            assert(val && "val cannot be null pointer");
            return write(*val);
        }

        template <typename T>
        bin_stream &write(const list<T> &list)
        {
            write(static_cast<ss_type>(list.size()));
            for (const auto &item : list) write(item);
            return *this;
        }

        template <typename T>
        bin_stream &write(const vector<T> &vec)
        {
            write(static_cast<ss_type>(vec.size()));
            for (const auto &item : vec) write(item);
            return *this;
        }

        bin_stream &write_pad(size_type n)
        {
            _data.insert(_data.end(), n, 0);
            return *this;
        }

        bin_stream &write_align(size_type a)
        {
            size_type pad = align_up(_data.size(), a) - _data.size();
            if (pad) write_pad(pad);
            return *this;
        }

        /**
         * @brief Writes a string to the stream.
         *
         * The length of the string is written first, followed by the string data.
         *
         * @param str String to write.
         * @return Reference to the stream to support chained calls.
         */
        bin_stream &write(const string &str)
        {
            _data.insert(_data.end(), str.begin(), str.end());
            _data.push_back('\0');
            return *this;
        }

        /**
         * @brief Reads a value of type T from the stream.
         *
         * @tparam T Type of the value to read.
         * @param val Reference where the read value will be stored.
         * @return Reference to the stream to support chained calls.
         * @throws runtime_error If there's not enough data in the stream.
         */
        template <typename T>
        bin_stream &read(T &val)
        {
            if (_pos <= _data.size() && sizeof(T) <= _data.size() - _pos)
            {
                memcpy(&val, _data.data() + _pos, sizeof(T));
                val = detail::swap_endian_scalar(val);
                _pos += sizeof(T);
            }
            else throw runtime_error("Error reading from stream");
            return *this;
        }

        template <typename T>
        bin_stream &read(T *&val)
        {
            assert(val && "val cannot be null pointer");
            return read(*val);
        }

        template <typename T>
        bin_stream &read(list<T> &list)
        {
            ss_type count;
            read(count);
            for (ss_type i = 0; i < count; ++i)
            {
                T item;
                read(item);
                list.push_back(item);
            }
            return *this;
        }

        template <typename T>
        bin_stream &read(vector<T> &vec)
        {
            ss_type count = 0u;
            read(count);
            const size_type remaining = size() - pos();
            if (count > remaining || static_cast<size_type>(count) > vec.max_size())
                throw runtime_error("Invalid vector size in stream");

            vec.resize(static_cast<size_type>(count));
            for (auto &el : vec) read(el);
            return *this;
        }

        /**
         * @brief Reads a string from the stream.
         *
         * @param str Reference where the read string will be stored.
         * @return Reference to the stream to support chained calls.
         */
        bin_stream &read(string &str)
        {
            str.clear();
            bool terminated = false;
            while (_pos < _data.size())
            {
                char ch = _data[_pos++];
                if (ch == '\0')
                {
                    terminated = true;
                    break;
                }
                str += ch;
            }
            if (!terminated) throw runtime_error("Unterminated string in stream");
            return *this;
        }

        /**
         * @brief Writes raw data to the stream.
         *
         * @param data Pointer to the raw data.
         * @param size Size of the data in bytes.
         * @return Reference to the stream to support chained calls.
         */
        template <typename T>
        bin_stream &write(T *data, size_type size)
        {
            if (size != 0u && data == nullptr) throw runtime_error("Null pointer passed to write");
            if (size != 0u && sizeof(T) > static_cast<size_type>(-1) / size)
                throw runtime_error("Stream write size overflow");

#ifdef ACUL_WORDS_BIGENDIAN
            if constexpr (acul::is_integral<T>::value || acul::is_floating_point<T>::value || acul::is_enum<T>::value)
            {
                for (size_type i = 0; i < size; ++i) write(data[i]);
                return *this;
            }
#endif
            const size_type byte_size = size * sizeof(T);
            const auto *bytes = reinterpret_cast<const_pointer>(data);
            if (byte_size != 0u) _data.insert(_data.end(), bytes, bytes + byte_size);
            return *this;
        }

        /**
         * @brief Reads raw data from the stream.
         *
         * @param data Pointer where the read data will be stored.
         * @param size Size of the data in bytes.
         * @return Reference to the stream to support chained calls.
         */
        template <typename T>
        bin_stream &read(T *data, size_type size)
        {
            if (size != 0u && data == nullptr) throw runtime_error("Null pointer passed to read");
            if (size != 0u && sizeof(T) > static_cast<size_type>(-1) / size)
                throw runtime_error("Stream read size overflow");

            const size_type byte_size = size * sizeof(T);
            if (byte_size != 0u)
            {
                if (_pos > _data.size() || byte_size > _data.size() - _pos)
                    throw runtime_error("Error reading from stream");
                memcpy(data, _data.data() + _pos, byte_size);
                _pos += byte_size;

#ifdef ACUL_WORDS_BIGENDIAN
                if constexpr (acul::is_integral<T>::value || acul::is_floating_point<T>::value || acul::is_enum<T>::value)
                    for (size_type i = 0; i < size; ++i) data[i] = detail::swap_endian_scalar(data[i]);
#endif
            }
            return *this;
        }

        /**
         * @brief Retrieves a constant pointer to the stream's data.
         * @return Constant pointer to the data.
         */
        const_pointer data() const { return _data.data(); }

        /**
         * @brief Retrieves a pointer to the stream's data.
         * @return Pointer to the data.
         */
        pointer data() { return _data.data(); }

        /**
         * @brief Gets the current position in the stream.
         * @return Current position.
         */
        size_type pos() const { return _pos; }

        /**
         * @brief Sets the current position in the stream.
         * @param pos Desired position.
         */
        void pos(size_type pos)
        {
            if (pos > _data.size()) throw out_of_range(_data.size(), pos);
            _pos = pos;
        }

        /**
         * @brief Gets the size of the data in the stream.
         * @return Size of the data.
         */
        size_type size() const { return _data.size(); }

        void size(size_type value)
        {
            if (value < _pos) throw out_of_range(_data.size(), value);
            _data.resize(value);
        }

        /**
         * @brief Shifts the stream position by the specified amount.
         * @param amount Amount to shift the position by.
         */
        void shift(size_type amount)
        {
            if (_pos > _data.size() || amount > _data.size() - _pos) throw out_of_range(_data.size(), _pos + amount);
            _pos += amount;
        }

        iterator begin() { return _data.begin(); }
        const_iterator begin() const { return _data.begin(); }
        const_iterator cbegin() const { return _data.begin(); }

        iterator end() { return _data.end(); }
        const_iterator end() const { return _data.end(); }
        const_iterator cend() const { return _data.end(); }

    private:
        vector<char> _data;
        size_type _pos;
    };
} // namespace acul
