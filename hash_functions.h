// hash_functions.h
#ifndef HASH_FUNCTIONS_H
#define HASH_FUNCTIONS_H

#include <functional>
#include <utility>

namespace std {
    template <>
    struct hash<std::pair<long long int, long long int>> {
        size_t operator()(const std::pair<long long int, long long int>& p) const {
            size_t h1 = std::hash<long long int>{}(p.first);
            size_t h2 = std::hash<long long int>{}(p.second);
            return h1 ^ (h2 << 1); // 通过位运算组合两个哈希值
        }
    };
}

#endif // HASH_FUNCTIONS_H
