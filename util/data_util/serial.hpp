#pragma once
#include <vector>

namespace data_util
{
    template <typename T>
    std::vector<uint8_t> serialize(const T& obj)
    {
        std::vector<uint8_t> result(sizeof(T));
        std::memcpy(result.data(), &obj, sizeof(T));
        return result;
    }

    template <typename T>
    T deserialize(const std::vector<uint8_t>& data)
    {
        T obj;
        std::memcpy(&obj, data.data(), sizeof(T));
        return obj;
    }

    template <typename T>
    T deserialize(const uint8_t* data)
    {
        T obj;
        std::memcpy(&obj, data, sizeof(T));
        return obj;
    }
}