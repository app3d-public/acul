#pragma once

#include <random>

namespace acul
{
    using mt19937 = std::mt19937;
    using mt19937_64 = std::mt19937_64;
    template <class T>
    using uniform_int_distribution = std::uniform_int_distribution<T>;
    using random_device = std::random_device;
}