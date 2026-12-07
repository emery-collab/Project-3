#pragma once

#include <vector>
#include <cstddef>

namespace ECSEngine {

template <typename T>
struct ComponentStorage {
    std::vector<T> mStorage;
    std::vector<bool> mValid;
    std::vector<std::size_t> mFreeList;
};

}  // namespace ECSEngine
