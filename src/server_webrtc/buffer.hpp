#include <cstddef>
#include <cstring>
#include <stdexcept>

template <std::size_t CAPA>
struct Buffer
{
    unsigned char store[CAPA];
    std::size_t offset{0};
    std::size_t use{0};

    bool read(unsigned char* out, std::size_t length)
    {
        size_t left = use - offset;
        if(length > left) return false;
        unsigned char* pCurrent = store + offset;
        std::memcpy(out, pCurrent, length);
        offset += length;
        return true;
    }

    bool write(const unsigned char* in, std::size_t length)
    {
        if(use+length>CAPA) return false;
        std::memcpy(store+offset, in, length);
        use += length;
        return true;
    }

    void reset() noexcept
    {
        offset = 0;
        use = 0;
    }

    std::size_t left() const noexcept { return use-offset; }
    std::size_t capacity() const noexcept { return CAPA; }
    bool empty() const noexcept { return offset == use; }
};