#pragma once
#include <acul/limits.hpp>
#include <acul/math.hpp>
#include <acul/scalars.hpp>
#include <acul/type_traits.hpp>
#include <string.h>

namespace acul::decimal
{
    // A normalized power of ten: significand * 2^(exponent - 63).
    struct Power
    {
        u64 significand;
        int exponent;
    };
    struct Powers
    {
        static constexpr int limit = 342;
        Power values[2 * limit + 1]{};

        // Carry 32 guard bits while building the lookup table. Across 342 steps
        // truncation contributes less than one unit in the stored 64-bit significand.
        constexpr Powers()
        {
            values[limit] = {u64(1) << 63, 0};
            for (int direction = -1; direction <= 1; direction += 2)
            {
                u32 words[4] = {0, 0, 0x80000000u, 0};
                int exponent = 0;
                for (int n = 1; n <= limit; ++n)
                {
                    if (direction > 0)
                    {
                        u64 carry = 0;
                        for (int i = 0; i < 3; ++i)
                        {
                            const u64 product = u64(words[i]) * 10 + carry;
                            words[i] = u32(product);
                            carry = product >> 32;
                        }
                        words[3] = u32(carry);
                        const int shift = carry >= 8 ? 4 : 3;
                        for (int i = 0; i < 3; ++i) words[i] = (words[i] >> shift) | (words[i + 1] << (32 - shift));
                        exponent += shift;
                    }
                    else
                    {
                        const int shift = words[2] >= 0xa0000000u ? 3 : 4;
                        u64 carry = 0;
                        for (int i = 0; i < 3; ++i)
                        {
                            const u64 shifted = (u64(words[i]) << shift) | carry;
                            words[i] = u32(shifted);
                            carry = shifted >> 32;
                        }
                        for (int i = 2; i >= 0; --i)
                        {
                            const u64 dividend = (carry << 32) | words[i];
                            words[i] = u32(dividend / 10);
                            carry = dividend % 10;
                        }
                        exponent -= shift;
                    }
                    values[limit + direction * n] = {(u64(words[2]) << 32) | words[1], exponent};
                }
            }
        }
    };
    inline constexpr Powers powers{};

    inline u64 multiply_high(u64 a, u64 b)
    {
#ifdef __SIZEOF_INT128__
        return u64((static_cast<unsigned __int128>(a) * b) >> 64);
#else
        const u64 cross = (a >> 32) * u32(b) + ((u64(u32(a)) * u32(b)) >> 32);
        return (a >> 32) * (b >> 32) + (cross >> 32) + ((u32(cross) + u64(u32(a)) * (b >> 32)) >> 32);
#endif
    }

    inline char *write_digits(u64 number, char *end)
    {
        static constexpr char pairs[] = "0001020304050607080910111213141516171819"
                                        "2021222324252627282930313233343536373839"
                                        "4041424344454647484950515253545556575859"
                                        "6061626364656667686970717273747576777879"
                                        "8081828384858687888990919293949596979899";
        while (number >= 100)
        {
            end -= 2;
            memcpy(end, pairs + 2 * (number % 100), 2);
            number /= 100;
        }
        if (number < 10) *--end = char('0' + number);
        else
        {
            end -= 2;
            memcpy(end, pairs + 2 * number, 2);
        }
        return end;
    }

    struct Decimal
    {
        u64 digits;
        int exponent;
    };

    template <class T>
    Decimal decompose(T value)
    {
        constexpr int bits = numeric_limits<T>::digits;
        static_assert(numeric_limits<T>::is_iec559);
        using UInt = conditional_t<sizeof(T) == sizeof(u32), u32, u64>;
        UInt encoding;
        memcpy(&encoding, &value, sizeof(value));
        constexpr u64 hidden_bit = u64(1) << (bits - 1);
        const int biased = int(encoding >> (bits - 1));
        int exponent = biased - (numeric_limits<T>::max_exponent - 1);
        u64 mantissa = ((encoding & (hidden_bit - 1)) | hidden_bit) << (63 - bits);
        int spacing_bits = bits;
        if (biased == 0)
        {
            const T fraction = math::frexp(value, &exponent);
            mantissa = u64(fraction * 0x1p63);
            --exponent;
            spacing_bits += exponent - (numeric_limits<T>::min_exponent - 1);
        }
        // Scale to at least max_digits10 significant digits, keeping guard bits.
        const int scale = numeric_limits<T>::max_digits10 - 1 - ((exponent * 78913) >> 18);
        const auto power = powers.values[Powers::limit + scale];
        const u64 scaled = multiply_high(mantissa, power.significand);
        const int shift = 61 - exponent - power.exponent;
        // mantissa has its leading bit at 62; the high product represents
        // value * 10^scale in units of 2^-shift.
        const u64 unit = u64(1) << shift;
        const u64 half_spacing = power.significand >> (spacing_bits + 2);
        // Allow for truncation in the high product and the cached power.
        const u64 below = biased > 1 && mantissa == (u64(1) << 62) ? half_spacing / 2 : half_spacing;
        u64 lower = (scaled - below + 3 + unit - 1) >> shift;
        u64 upper = (scaled + half_spacing - 3) >> shift;
        u64 digits = (scaled + unit / 2) >> shift;
        int decimal_exponent = -scale;
        while ((lower + 9) / 10 <= upper / 10)
        {
            lower = (lower + 9) / 10;
            upper /= 10;
            digits = (digits + 5) / 10;
            ++decimal_exponent;
        }
        if (digits < lower) digits = lower;
        if (digits > upper) digits = upper;
        return {digits, decimal_exponent};
    }

    template <class T>
    int round_trip(T value, char *buffer, size_t size)
    {
        char text[32], storage[20];
        char *start = size >= sizeof(text) ? buffer : text;
        char *out = start;
        if (math::signbit(value))
        {
            *out++ = '-';
            value = -value;
        }
        if (value == 0) *out++ = '0';
        else if (!math::isfinite(value))
        {
            memcpy(out, math::isnan(value) ? "nan" : "inf", 3);
            out += 3;
        }
        else
        {
            const auto number = decompose(value);
            char *end = storage + sizeof(storage);
            const char *digits = write_digits(number.digits, end);
            const int count = int(end - digits);
            const int point = count + number.exponent;
            if (point <= -4 || point > (count > 6 ? count : 6))
            {
                *out++ = *digits++;
                if (count > 1)
                {
                    *out++ = '.';
                    memcpy(out, digits, count - 1);
                    out += count - 1;
                }
                *out++ = 'e';
                const int exp = point - 1;
                if (exp < 0) *out++ = '-';
                const char *e = write_digits(exp < 0 ? -exp : exp, end);
                memcpy(out, e, end - e);
                out += end - e;
            }
            else if (point <= 0)
            {
                *out++ = '0';
                *out++ = '.';
                memset(out, '0', -point);
                out -= point;
                memcpy(out, digits, count);
                out += count;
            }
            else
            {
                const int head = point < count ? point : count;
                memcpy(out, digits, head);
                out += head;
                if (point < count)
                {
                    *out++ = '.';
                    memcpy(out, digits + point, count - point);
                    out += count - point;
                }
                else
                {
                    memset(out, '0', point - count);
                    out += point - count;
                }
            }
        }
        const size_t length = out - start;
        if (size <= length) return 0;
        if (start != buffer) memcpy(buffer, text, length);
        buffer[length] = 0;
        return int(length);
    }
} // namespace acul::decimal
