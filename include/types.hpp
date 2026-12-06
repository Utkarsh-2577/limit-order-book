#pragma once

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>

using i64 = long long;
using u64 = unsigned long long;
using ld = long double;

#ifdef LOCAL
#define CHECK(cond, msg) do{ \
    if(!(cond)){ \
        std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " (" << #cond << ") -> " << (msg) << "\n"; \
        std::abort(); \
    } \
}while(false)
#define DBG(x) std::cerr << "[" << #x << " = " << (x) << "]\n"
#else
#define CHECK(cond, msg) ((void)0)
#define DBG(x) ((void)0)
#endif

namespace Core{
    constexpr ld EPS = 1e-9L;

    inline bool eq(ld a, ld b, ld eps = EPS){
        return std::fabsl(a-b) <= eps;
    }

    inline i64 to_fixed(ld val, i64 scale = 10000){
        return std::llroundl(val*scale);
    }

    struct RNG{
        std::mt19937_64 gen;
        RNG(u64 seed = 42) : gen(seed){}
        i64 next_int(i64 l, i64 r){
            return std::uniform_int_distribution<i64>(l, r)(gen);
        }
        ld next_real(ld l = 0.0L, ld r = 1.0L){
            return std::uniform_real_distribution<ld>(l, r)(gen);
        }
    };
}