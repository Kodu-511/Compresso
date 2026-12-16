#pragma once

#include <cstddef>
#include <cstdint>

class CRC32 {
public:
    static uint32_t compute(const uint8_t* data, size_t length) {
        const Table& table = tableInstance();
        uint32_t crc = 0xFFFFFFFFu;
        for (size_t i = 0; i < length; ++i) {
            crc = table.entries[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
        }
        return crc ^ 0xFFFFFFFFu;
    }

private:
    struct Table {
        uint32_t entries[256];

        Table() {
            for (uint32_t i = 0; i < 256; ++i) {
                uint32_t c = i;
                for (int bit = 0; bit < 8; ++bit) {
                    c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
                }
                entries[i] = c;
            }
        }
    };

    static const Table& tableInstance() {
        static const Table table;
        return table;
    }
};