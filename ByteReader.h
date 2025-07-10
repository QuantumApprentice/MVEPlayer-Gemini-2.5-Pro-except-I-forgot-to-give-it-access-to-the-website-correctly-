// ByteReader.h - A helper to safely read from a byte buffer.
#include <cstdint>
#include <vector>
#include <stdexcept>

// Assumes Little-Endian reads, which is critical for this format.
class ByteReader {
public:
    explicit ByteReader(const std::vector<uint8_t>& data) 
        : m_data(data), m_cursor(0) {}

    uint16_t ReadUInt16() {
        if (m_cursor + 2 > m_data.size()) {
            throw std::out_of_range("ReadUInt16: Out of bounds read");
        }
        uint16_t value = static_cast<uint16_t>(m_data[m_cursor]) |
                         (static_cast<uint16_t>(m_data[m_cursor + 1]) << 8);
        m_cursor += 2;
        return value;
    }

private:
    const std::vector<uint8_t>& m_data;
    size_t m_cursor;
};
