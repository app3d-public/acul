#include <acul/math.hpp>
#include <acul/string/utils.hpp>
#include <acul/type_traits.hpp>
#include <cassert>

#ifdef _WIN32
    #include <winnls.h>
#endif

namespace acul
{
    u16string utf8_to_utf16(const string &src)
    {
        u16string out;
        for (size_t i = 0; i < src.size();)
        {
            const auto first = static_cast<u8>(src[i++]);
            u32 cp = first;
            size_t count = 0;
            u32 minimum = 0;
            if (first >= 0xC2 && first <= 0xDF)
            {
                cp = first & 0x1F;
                count = 1;
                minimum = 0x80;
            }
            else if (first >= 0xE0 && first <= 0xEF)
            {
                cp = first & 0x0F;
                count = 2;
                minimum = 0x800;
            }
            else if (first >= 0xF0 && first <= 0xF4)
            {
                cp = first & 0x07;
                count = 3;
                minimum = 0x10000;
            }
            else if (first >= 0x80) throw runtime_error("Invalid UTF-8 string.");
            if (count > src.size() - i) throw runtime_error("Invalid UTF-8 string.");
            for (size_t j = 0; j < count; ++j)
            {
                const auto next = static_cast<u8>(src[i++]);
                if ((next & 0xC0) != 0x80) throw runtime_error("Invalid UTF-8 string.");
                cp = (cp << 6) | (next & 0x3F);
            }
            if (cp < minimum || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
                throw runtime_error("Invalid UTF-8 string.");
            if (cp < 0x10000) out.push_back(static_cast<char16_t>(cp));
            else
            {
                cp -= 0x10000;
                out.push_back(static_cast<char16_t>(0xD800 + (cp >> 10)));
                out.push_back(static_cast<char16_t>(0xDC00 + (cp & 0x3FF)));
            }
        }
        return out;
    }

    string utf16_to_utf8(const u16string &src)
    {
        string out;
        for (size_t i = 0; i < src.size(); ++i)
        {
            u32 cp = src[i];
            if (cp >= 0xD800 && cp <= 0xDBFF)
            {
                if (++i >= src.size() || src[i] < 0xDC00 || src[i] > 0xDFFF)
                    throw runtime_error("Invalid UTF-16 string.");
                cp = 0x10000 + ((cp - 0xD800) << 10) + (src[i] - 0xDC00);
            }
            else if (cp >= 0xDC00 && cp <= 0xDFFF) throw runtime_error("Invalid UTF-16 string.");
            if (cp < 0x80) out.push_back(static_cast<char>(cp));
            else if (cp < 0x800)
            {
                out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
            else if (cp < 0x10000)
            {
                out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
            else
            {
                out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
        }
        return out;
    }

    string strip_controls(const string &input_str, size_t max)
    {
        string output;
        int from = -1;
        int length = -1;
        for (auto v : input_str)
        {
            if (v != '\f' && v != '\n' && v != '\r' && v != '\t' && v != '\v')
            {
                output += v;
                if (v != ' ')
                {
                    if (from == -1) from = output.size() - 1;
                    length = output.size() - 1;
                }
            }
        }
        if (from == -1 || length == -1) return {};
        size_t to = length - from + 1;
        if (to > max) to = max;
        return output.substr(from, to);
    }

#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wvla-cxx-extension"
#endif
    string format(const char *format, ...) noexcept
    {
        string result;
        va_list args;
        va_start(args, format);

        va_list args_copy;
        va_copy(args_copy, args);
        int size = vsnprintf(nullptr, 0, format, args_copy) + 1;
        va_end(args_copy);

        if (size <= 1) result = "";
        else
        {
            char buf[size];
            vsnprintf(buf, size, format, args);
            result = string(buf, buf + size - 1);
        }

        va_end(args);
        return result;
    }

    string format_va_list(const char *format, va_list args) noexcept
    {
        string result;
        va_list args_copy;
        va_copy(args_copy, args);
        int size = vsnprintf(nullptr, 0, format, args_copy) + 1;
        va_end(args_copy);
        if (size <= 1) result = "";
        else
        {
            char buf[size];
            va_copy(args_copy, args);
            vsnprintf(buf, size, format, args_copy);
            va_end(args_copy);
            result = string(buf, buf + size - 1);
        }
        return result;
    }

    template <typename T>
    int float_to_string(T value, char *buffer, size_t buffer_size, int precision)
    {
        assert(buffer != nullptr && "buffer must not be null");
        assert(precision >= 0 && precision <= 9 && "precision must be between 0 and 9");
        if (buffer_size < 2 || !acul::math::isfinite(value)) return 0;

        char *ptr = buffer;
        char *end = buffer + buffer_size;

        // Sign
        if (value < static_cast<T>(0))
        {
            if (ptr == end) return 0;

            *ptr++ = '-';
            value = -value;
        }

        if (static_cast<long double>(value) > static_cast<long double>(UINT64_MAX)) return 0;

        static constexpr u64 powers_of_10[] = {1ULL,           10ULL,           100ULL,       1'000ULL,
                                               10'000ULL,      100'000ULL,      1'000'000ULL, 10'000'000ULL,
                                               100'000'000ULL, 1'000'000'000ULL};

        const u64 scale = powers_of_10[precision];

        u64 integer = static_cast<u64>(value);
        T fraction = value - static_cast<T>(integer);
        u64 fractional = static_cast<u64>(fraction * static_cast<T>(scale) + static_cast<T>(0.5));

        if (fractional >= scale && precision != 0)
        {
            fractional = 0;
            ++integer;
        }
        else if (precision == 0 && fraction >= static_cast<T>(0.5)) ++integer;

        // Integer part.
        char reverse[32];
        int digits = 0;

        do
        {
            reverse[digits++] = static_cast<char>('0' + integer % 10);
            integer /= 10;
        } while (integer != 0);

        if (static_cast<size_t>(end - ptr) < static_cast<size_t>(digits)) return 0;

        while (digits != 0) *ptr++ = reverse[--digits];

        if (precision == 0) return static_cast<int>(ptr - buffer);
        if (static_cast<size_t>(end - ptr) < static_cast<size_t>(precision + 1)) return 0;
        *ptr++ = '.';

        char *fraction_begin = ptr;
        ptr += precision;

        for (int i = 0; i < precision; ++i)
        {
            *--ptr = static_cast<char>('0' + fractional % 10);
            fractional /= 10;
        }

        ptr = fraction_begin + precision;
        return static_cast<int>(ptr - buffer);
    }

    template <typename T>
    int decimal_to_string(T value, char *buffer)
    {
        static_assert(acul::is_integral_v<T>);

        using U = acul::make_unsigned_t<T>;

        constexpr size_t max_digits = acul::numeric_limits<U>::digits10 + 1;

        U unsigned_value;
        bool negative = false;

        if constexpr (acul::is_signed_v<T>)
        {
            if (value < 0)
            {
                negative = true;
                unsigned_value = U(0) - static_cast<U>(value);
            }
            else unsigned_value = static_cast<U>(value);
        }
        else unsigned_value = value;

        char reverse[max_digits + (acul::is_signed_v<T> ? 1 : 0)];
        char *end = reverse + sizeof(reverse);
        char *ptr = end;

        do
        {
            *--ptr = static_cast<char>('0' + unsigned_value % 10);
            unsigned_value /= 10;
        } while (unsigned_value != 0);

        if (negative) *--ptr = '-';

        const size_t length = static_cast<size_t>(end - ptr);
        memcpy(buffer, ptr, length);
        return static_cast<int>(length);
    }

    int to_string(int value, char *buffer) { return decimal_to_string(value, buffer); }
    int to_string(unsigned value, char *buffer) { return decimal_to_string(value, buffer); }
    int to_string(long value, char *buffer) { return decimal_to_string(value, buffer); }
    int to_string(unsigned long value, char *buffer) { return decimal_to_string(value, buffer); }
    int to_string(long long value, char *buffer) { return decimal_to_string(value, buffer); }
    int to_string(unsigned long long value, char *buffer) { return decimal_to_string(value, buffer); }

    int to_string(f32 value, char *buffer, size_t buffer_size, int precision)
    {
        return float_to_string(value, buffer, buffer_size, precision);
    }

    int to_string(f64 value, char *buffer, size_t buffer_size, int precision)
    {
        return float_to_string(value, buffer, buffer_size, precision);
    }
#if defined(__clang__)
    #pragma clang diagnostic pop
#endif

    bool stoi(const char *&str, int &value)
    {
        const char *ptr = str;
        int sign = 1;

        while (is_space(*ptr)) ++ptr;

        if (*ptr == '-' || *ptr == '+') sign = (*ptr++ == '-') ? -1 : 1;

        int result = 0;
        while (is_digit(*ptr)) result = (result * 10) + (*ptr++ - '0');

        value = result * sign;
        str = ptr;
        return (sign == 1) ? (result != 0) : true;
    }

    bool stoull(const char *&str, unsigned long long &value)
    {
        const char *ptr = str;
        while (is_space(*ptr)) ++ptr;
        if (!is_digit(*ptr)) return false;

        const char *digits = ptr;
        unsigned long long result = *ptr++ - '0';
        while (is_digit(*ptr)) result = result * 10 + (*ptr++ - '0');

        // Keep the hot loop unchanged for short numbers. Unsigned wraparound
        // is well-defined, so only long inputs need validation before publishing.
        using bounds = acul::numeric_limits<unsigned long long>;
        if (ptr - digits > bounds::digits10)
        {
            while (digits != ptr && *digits == '0') ++digits;
            if (ptr - digits > bounds::digits10 + 1) return false;
            if (ptr - digits == bounds::digits10 + 1)
            {
                unsigned long long prefix = 0;
                const char *last = ptr - 1;
                while (digits != last) prefix = prefix * 10 + (*digits++ - '0');
                if (prefix > bounds::max() / 10 ||
                    (prefix == bounds::max() / 10 && static_cast<unsigned>(*last - '0') > bounds::max() % 10))
                    return false;
            }
        }

        value = result;
        str = ptr;
        return true;
    }

    bool stoull_hex(const char *&str, unsigned long long &value)
    {
        const char *ptr = str;

        while (is_space(*ptr)) ++ptr;

        if (ptr[0] == '0' && (ptr[1] == 'x' || ptr[1] == 'X')) ptr += 2;
        if (!isxdigit(*ptr)) return false;

        unsigned long long result = 0;

        while (isxdigit(*ptr))
        {
            unsigned long long digit = 0;

            if (*ptr >= '0' && *ptr <= '9') digit = *ptr - '0';
            else if (*ptr >= 'a' && *ptr <= 'f') digit = 10 + (*ptr - 'a');
            else if (*ptr >= 'A' && *ptr <= 'F') digit = 10 + (*ptr - 'A');

            if (result > (ULLONG_MAX - digit) / 16) return false;

            result = result * 16 + digit;
            ++ptr;
        }

        value = result;
        str = ptr;
        return true;
    }

    // Compare the input against the exact midpoint between low and its next
    // binary64 neighbour. A midpoint needs at most 768 decimal digits.
    static bool rounds_above_midpoint(const char *first, const char *end, int order, u64 low)
    {
        const int biased = static_cast<int>(low >> 52);
        const u64 fraction = low & ((u64{1} << 52) - 1);
        u64 mantissa = 2 * (biased ? (u64{1} << 52) + fraction : fraction) + 1;
        const int shift = (biased ? biased - 1023 : -1022) - 53;
        constexpr u32 base = 1000000000;
        u32 words[86];
        int used = 0;
        do
        {
            words[used++] = mantissa % base;
            mantissa /= base;
        } while (mantissa);
        const u32 factor = shift < 0 ? 5 : 2;
        const int chunk = shift < 0 ? 12 : 29;
        for (int left = shift < 0 ? -shift : shift; left > 0;)
        {
            const int step = min(left, chunk);
            u32 multiplier = 1;
            if (step == chunk) multiplier = shift < 0 ? 244140625u : (1u << 29);
            else
                for (int i = 0; i < step; ++i) multiplier *= factor;
            u64 carry = 0;
            for (int i = 0; i < used; ++i)
            {
                const u64 product = u64(words[i]) * multiplier + carry;
                words[i] = product % base;
                carry = product / base;
            }
            if (carry) words[used++] = static_cast<u32>(carry);
            left -= step;
        }
        u32 divisor = 1;
        int midpoint_order = 9 * (used - 1) + min(shift, 0);
        while (words[used - 1] / divisor >= 10)
        {
            divisor *= 10;
            ++midpoint_order;
        }
        if (order != midpoint_order) return order > midpoint_order;
        while (used)
        {
            u32 word = words[--used];
            while (divisor)
            {
                if (first != end && *first == '.') ++first;
                const unsigned digit = first == end ? 0 : *first++ - '0';
                if (digit != word / divisor) return digit > word / divisor;
                word %= divisor;
                divisor /= 10;
            }
            divisor = base / 10;
        }
        while (first != end)
        {
            const char ch = *first++;
            if (ch != '.' && ch != '0') return true;
        }
        return (low & 1) != 0;
    }

#if defined(__SIZEOF_INT128__)
    // Each entry is floor(2^(63 + bit_width(10^k)) / 10^k), k = 8, 16, ...
    // The cached reciprocal is less than one unit below its exact value.
    static bool scale_negative_decimal(u64 significand, int exponent, f64 &result)
    {
        static constexpr u64 reciprocal[] = {
            0xabcc77118461cefcULL, 0xe69594bec44de15bULL, 0x9abe14cd44753b52ULL, 0xcfb11ead453994baULL,
            0x8b61313bbabce2c6ULL, 0xbb127c53b17ec159ULL, 0xfb158592be068d2eULL, 0xa87fea27a539e9a5ULL,
            0xe2280b6c20dd5232ULL, 0x97c560ba6b0919a5ULL, 0xcbb41ef979346bcaULL, 0x88b402f7fd75539bULL,
            0xb77ada0617e3bbcbULL, 0xf64335bcf065d37dULL, 0xa54394fe1eedb8feULL, 0xddd0467c64bce4a0ULL,
            0x94db483840b717efULL, 0xc7caba6e7c5382c8ULL, 0x8613fd0145877585ULL, 0xb3f4e093db73a093ULL,
            0xf18899b1bc3f8ca1ULL, 0xa21727db38cb002fULL, 0xd98ddaee19068c76ULL, 0x91ff83775423cc06ULL,
            0xc3f490aa77bd60fcULL, 0x8380dea93da4bc60ULL, 0xb080392cc4349decULL, 0xece53cec4a314ebdULL,
            0x9efa548d26e5a6e1ULL, 0xd5605fcdcf32e1d6ULL, 0x8f31cc0937ae58d2ULL, 0xc0314325637a1939ULL,
            0x80fa687f881c7f8eULL, 0xad1c8eab5ee43b66ULL, 0xe858ad248f5c22c9ULL, 0x9becce62836ac577ULL,
            0xd1476e2c07286faaULL, 0x8c71dcd9ba0b4925ULL, 0xbc807527ed3e12bcULL, 0xfd00b897478238d0ULL,
            0xa9c98d8ccb009506ULL, 0xe3e27a444d8d98b7ULL, 0x98ee4a22ecf3188bULL};
        static constexpr u32 powers[] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000};
        const unsigned group = (static_cast<unsigned>(-exponent) + 7) / 8;
        const u32 multiplier = powers[8 * group + exponent];
        if (significand > numeric_limits<u64>::max() / multiplier) return false;
        significand *= multiplier;
        const int leading = std::countl_zero(significand);
        significand <<= leading;
        using wide = unsigned __int128;
        const wide product = wide(significand) * reciprocal[group - 1];
        const int top = (product >> 127) ? 127 : 126;
        // floor(k * log2(10)) for the multiples of eight in the table.
        const int binary_exponent = top - leading - 64 - static_cast<int>((8 * group * 217706u) >> 16);
        if (binary_exponent < -1022) return false;
        const int shift = top - 52;
        const wide half = wide{1} << (shift - 1);
        const wide mask = 2 * half - 1;
        const wide remainder = product & mask;
        if (remainder < half && half - remainder < significand) return false;
        // The exact product is strictly greater than the lower bound.
        const u64 rounded = static_cast<u64>(product >> shift) + (remainder >= half);
        result = std::bit_cast<f64>((u64(binary_exponent + 1022) << 52) + rounded);
        return true;
    }
#endif

    bool stod(const char *&str, const char *end, f64 &value)
    {
        const char *p = str;
        const bool negative = p != end && *p == '-';
        if (negative) ++p;
        const char *start = p;
        const char *point = nullptr;
        const char *first = nullptr;
        u64 significand = 0;
        int kept = 0;
        while (p != end)
        {
            if (*p == '.' && !point) point = p;
            else if (*p < '0' || *p > '9') break;
            else if (first || *p != '0')
            {
                if (!first) first = p;
                if (kept < 19)
                {
                    significand = significand * 10 + (*p - '0');
                    ++kept;
                }
            }
            ++p;
        }
        if (p == start || (point == start && p == start + 1)) return false;
        const char *digits_end = p;
        if (!point) point = p;
        i64 order = first ? point - first - (first < point) : 0;
        if (p != end && (*p == 'E' || *p == 'e'))
        {
            const char *q = p + 1;
            const bool minus = q != end && *q == '-';
            if (q != end && (*q == '+' || minus)) ++q;
            const char *exponent_start = q;
            i64 exponent = 0;
            while (q != end && *q >= '0' && *q <= '9')
            {
                if (exponent <= (numeric_limits<i64>::max() - 9) / 10) exponent = exponent * 10 + (*q - '0');
                else exponent = numeric_limits<i64>::max();
                ++q;
            }
            if (q != exponent_start)
            {
                p = q;
                if (minus) order = max(order, numeric_limits<i64>::min() + exponent) - exponent;
                else order = min(order, numeric_limits<i64>::max() - exponent) + exponent;
            }
        }

        f64 result = 0;
        if (first)
        {
            if (order < -324 || order > 308) return false;
            const int exponent = static_cast<int>(order) + 1 - kept;
            static constexpr f64 powers[] = {1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
                                             1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
            if (kept < 19 && significand <= (u64{1} << 53) && exponent >= -22 && exponent <= 22)
            {
                // Both operands are exactly representable. One operation rounds the result.
                result = static_cast<f64>(significand);
                result = exponent < 0 ? result / powers[-exponent] : result * powers[exponent];
                value = negative ? -result : result;
                str = p;
                return true;
            }
#if defined(__SIZEOF_INT128__)
            if (exponent < 0 && kept < 19 && scale_negative_decimal(significand, exponent, result))
            {
                value = negative ? -result : result;
                str = p;
                return true;
            }
#endif
            if constexpr (numeric_limits<long double>::digits >= 64 &&
                          numeric_limits<long double>::min_exponent < -1200)
            {
                static constexpr long double steps[] = {1e1L, 1e2L, 1e4L, 1e8L, 1e16L, 1e32L, 1e64L, 1e128L, 1e256L};
                long double estimate = significand;
                unsigned magnitude = static_cast<unsigned>(exponent < 0 ? -exponent : exponent);
                for (long double step : steps)
                {
                    if (magnitude & 1) estimate = exponent < 0 ? estimate / step : estimate * step;
                    magnitude >>= 1;
                    if (!magnitude) break;
                }
                // At most nine rounded factors and operations, plus a discarded
                // decimal suffix smaller than one unit of a 19-digit significand.
                const long double margin = estimate * (32 * numeric_limits<long double>::epsilon() + 1e-18L);
                const f64 low = static_cast<f64>(estimate - margin);
                const f64 high = static_cast<f64>(estimate + margin);
                const u64 low_bits = bit_cast<u64>(low);
                if (bit_cast<u64>(high) - low_bits <= 1)
                {
                    result = low;
                    if (low != high && rounds_above_midpoint(first, digits_end, static_cast<int>(order), low_bits))
                        result = high;
                    if (!result || !math::isfinite(result)) return false;
                    value = negative ? -result : result;
                    str = p;
                    return true;
                }
            }
            // Every binary64 rounding midpoint is a multiple of 10^-1075.
            // Below that place only the presence of a nonzero tail matters.
            u8 decimal[309 + 1075]{};
            int begin = 308 - static_cast<int>(order);
            int limit = begin;
            bool sticky = false;
            for (const char *q = first; q != digits_end; ++q)
            {
                if (*q == '.') continue;
                if (limit < static_cast<int>(sizeof(decimal))) decimal[limit++] = *q - '0';
                else if (*q != '0') sticky = true;
            }
            while (limit > begin && !decimal[limit - 1]) --limit;
            // Emit integer bits low to high, retaining the top 53 and a guard bit.
            u64 bits = 0;
            int scale = 0;
            int count = 0;
            while (begin < 309)
            {
                unsigned carry = 0;
                for (int i = begin; i < 309; ++i)
                {
                    unsigned digit = carry * 10 + decimal[i];
                    decimal[i] = digit / 2;
                    carry = digit % 2;
                }
                if (count < 54) bits |= u64(carry) << count++;
                else
                {
                    sticky |= (bits & 1) != 0;
                    bits = (bits >> 1) | (u64(carry) << 53);
                    ++scale;
                }
                while (begin < 309 && !decimal[begin]) ++begin;
            }
            // Emit fractional bits high to low down to the subnormal guard position.
            while (count < 54 && scale > -1075 && limit > 309)
            {
                unsigned carry = 0;
                for (int i = limit; i-- > 309;)
                {
                    unsigned digit = 2 * decimal[i] + carry;
                    decimal[i] = digit % 10;
                    carry = digit / 10;
                }
                while (limit > 309 && !decimal[limit - 1]) --limit;
                bits = (bits << 1) | carry;
                if (bits) ++count;
                --scale;
            }
            sticky |= limit > 309;
            if (count == 54 || scale == -1075)
            {
                const bool round_up = (bits & 1) && (sticky || (bits & 2));
                bits = (bits >> 1) + round_up;
                ++scale;
            }
            result = math::ldexp(static_cast<f64>(bits), scale);
            if (!result || !math::isfinite(result)) return false;
        }
        value = negative ? -result : result;
        str = p;
        return true;
    }

    bool stof(const char *&str, f32 &value)
    {
        const char *ptr = str;
        bool negative = false;

        // Skip white spaces
        while (is_space(static_cast<unsigned char>(*ptr))) ++ptr;

        // Check optional sign
        if (*ptr == '+')
        {
            ++ptr;
        }
        else if (*ptr == '-')
        {
            negative = true;
            ++ptr;
        }

        // Parse integer part
        if (!is_digit(static_cast<unsigned char>(*ptr))) return false;

        f32 result = 0.0f;

        while (is_digit(static_cast<unsigned char>(*ptr)))
        {
            result *= 10.0f;
            result += static_cast<f32>(*ptr - '0');
            ++ptr;
        }

        // Parse fractional part
        if (*ptr == '.')
        {
            ++ptr;

            f32 scale = 0.1f;

            while (is_digit(static_cast<unsigned char>(*ptr)))
            {
                result += static_cast<f32>(*ptr - '0') * scale;
                scale *= 0.1f;
                ++ptr;
            }
        }

        // Parse exponential part
        if (*ptr == 'e' || *ptr == 'E')
        {
            ++ptr;

            bool exponent_negative = false;

            if (*ptr == '+')
            {
                ++ptr;
            }
            else if (*ptr == '-')
            {
                exponent_negative = true;
                ++ptr;
            }

            if (!is_digit(static_cast<unsigned char>(*ptr))) return false;

            int exponent_part = 0;

            while (is_digit(static_cast<unsigned char>(*ptr)))
            {
                exponent_part *= 10;
                exponent_part += *ptr - '0';
                ++ptr;
            }

            const f32 exponent_scale = acul::math::pow(10.0f, static_cast<f32>(exponent_part));

            if (exponent_negative) result /= exponent_scale;
            else result *= exponent_scale;
        }

        value = negative ? -result : result;

        str = ptr;
        return true;
    }

    string read_word(const char *&str)
    {
        const char *begin = str;
        while (is_space(*begin)) ++begin;
        const char *end = begin;
        while (*end && !is_space(*end)) ++end;
        str = end;
        return string(begin, end);
    }
} // namespace acul
