#pragma once
#include <vector>

namespace protocol::H264
{
    class SEIHandle
    {
    public:
        static std::vector<uint8_t> build(uint8_t* data, size_t size)
        {
            size_t length{4+1+1+1+16+size+1};
            size_t offset{0};
            std::vector<uint8_t> SEI(length, 0);
            std::vector<uint8_t> uuid(16, 0xcd);

            SEI[0] = 0x00; SEI[1] = 0x00; SEI[2] = 0x00; SEI[3] = 0x01;
            SEI[4] = 0x06;
            SEI[5] = 0x05;
            SEI[6] = size+16;
            offset += 7;
            
            memcpy(SEI.data()+offset, uuid.data(), 16);
            offset += 16;

            memcpy(SEI.data()+offset, data, size);
            offset += size;

            SEI[offset] = 0x80;
            return SEI;
        }

        /**
         * 首帧通常仅SPS/PPS/AUD
         * 第2帧/第1个IDR开始后 才会传输SEI
         */
        static bool extract(uint8_t* data, size_t size, std::vector<uint8_t> out)
        {
            std::vector<uint8_t> sei_data;
            if(!data || size < 24) return false;
            size_t pos{0}, edge_pos{size-24};
            while(pos <= edge_pos)
            {
                if(data[pos+0] != 0) { pos+=1; continue; }
                if(data[pos+1] != 0) { pos+=2; continue; }
                if(data[pos+2] != 0) { pos+=3; continue; }
                if(data[pos+3] != 1) { pos+=4; continue; }
                pos += 4;

                unsigned char* pCurrent{data+pos};
                if(m_is_sei(pCurrent))
                {
                    uint8_t length = pCurrent[2];
                    out.resize(length);
                    memcpy(out.data(), pCurrent+3, length);
                    return true;
                }
            }
            return false;
        }
    private:
        static bool m_is_start_code(uint8_t* ptr)
        {
            return ptr[0]==0 && ptr[1]==0 && ptr[2]==0 && ptr[3]==1;
        }
        static bool m_is_sei(uint8_t* ptr)
        {
            return ptr[0]==0x06 && ptr[1]==0x05;
        }
    };
}