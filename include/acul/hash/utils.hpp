#ifndef APP_ACUL_CRC32_H
#define APP_ACUL_CRC32_H

#include "../detail/isa/dispatch.hpp"
#include "../random.hpp"
#include "../scalars.hpp"

namespace acul
{
    using std::hash;

    struct id_gen
    {
        id_gen() : gen(random_device{}()), dist(0, UINT64_MAX) {}

        u64 operator()() { return dist(gen); }

    private:
        mt19937_64 gen;
        uniform_int_distribution<u64> dist;
    };

    inline u32 crc32(u32 crc, const char *buf, size_t len) { return detail::g_isa_dispatcher.crc32(crc, buf, len); }

    template <class T>
    inline void hash_combine(size_t &seed, const T &v)
    {
        hash<T> hasher;
        seed ^= hasher(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    }
} // namespace acul

#endif