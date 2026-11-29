/* Based by https://github.com/corsix/fast-crc32/
 MIT licensed */

#include <acul/array.hpp>
#include <acul/scalars.hpp>

namespace acul::detail::scalar
{
    constexpr array<u32, 256> generate_crc32_table()
    {
        constexpr u32 polynomial = 0x82F63B78;
        array<u32, 256> table{};
        for (u32 i = 0; i < 256; ++i)
        {
            u32 crc = i;
            for (u32 j = 0; j < 8; ++j)
            {
                if (crc & 1) crc = (crc >> 1) ^ polynomial;
                else crc >>= 1;
            }
            table[i] = crc;
        }
        return table;
    }

    constexpr auto crc32_table = generate_crc32_table();

    u32 crc32(u32 crc0, const char *buf, size_t len)
    {
        u32 crc = ~crc0;

        for (size_t i = 0; i < len; ++i)
        {
            uint8_t byte = static_cast<uint8_t>(buf[i]);
            crc = (crc >> 8) ^ crc32_table[(crc ^ byte) & 0xFF];
        }
        return ~crc;
    }
} // namespace acul::detail::scalar