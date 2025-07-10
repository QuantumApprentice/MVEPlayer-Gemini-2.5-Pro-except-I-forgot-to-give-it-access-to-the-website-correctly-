// mve_parser.cpp
#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <string>
#include <memory>
#include <stdexcept>

// --- Start of code from the previous example (for a single-file build) ---

// A helper to safely read from a byte buffer.
// Assumes Little-Endian reads.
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

// The internal state of the decoder.
struct TimingState {
    uint16_t delay = 1;
    uint16_t rate = 30;
};

struct DecoderState {
    TimingState timing;
    // In a full implementation: Palette, Frame Buffers, Audio Buffers, etc.
};

// Opcodes for type safety and clarity
enum class MveOpcode : uint8_t {
    EndOfStream     = 0x00,
    EndOfFrame      = 0x01,
    DefinePalette   = 0x02,
    CreateTimer     = 0x08,
    // ... other opcodes
};

// Represents the outcome of decoding a single chunk
enum class DecodeResult {
    Success,
    EndOfStream,
    Error,
    Ignored // For unhandled but non-critical opcodes
};

class MveDecoder {
public:
    MveDecoder() : m_state(std::make_unique<DecoderState>()) {}

    DecodeResult DecodeChunk(const std::vector<uint8_t>& chunkData) {
        if (chunkData.size() < 3) return DecodeResult::Error;

        // The chunk data we receive from the file parser will be the *entire* chunk.
        // We need to re-parse the header here to get the opcode.
        uint8_t opcode_val = chunkData[2];
        std::vector<uint8_t> payload(chunkData.begin() + 3, chunkData.end());

        switch (static_cast<MveOpcode>(opcode_val)) {
            case MveOpcode::CreateTimer:
                return HandleCreateTimer(payload);
            case MveOpcode::EndOfStream:
                return DecodeResult::EndOfStream;
            // Add other cases here as you implement them
            // case MveOpcode::DefinePalette:
            //     return HandleDefinePalette(payload);
            default:
                // Successfully ignore opcodes we don't handle yet
                return DecodeResult::Ignored; 
        }
    }

    const DecoderState& GetState() const { return *m_state; }

private:
    DecodeResult HandleCreateTimer(const std::vector<uint8_t>& payload) {
        if (payload.size() < 4) {
            std::cerr << "Error: CreateTimer chunk has insufficient data." << std::endl;
            return DecodeResult::Error;
        }
        try {
            ByteReader reader(payload);
            m_state->timing.delay = reader.ReadUInt16();
            m_state->timing.rate = reader.ReadUInt16();
            if (m_state->timing.rate == 0) m_state->timing.rate = 1;
        } catch (const std::exception& e) {
            std::cerr << "Error parsing CreateTimer: " << e.what() << std::endl;
            return DecodeResult::Error;
        }
        std::cout << "  Parsed CreateTimer: Delay=" << m_state->timing.delay 
                  << ", Rate=" << m_state->timing.rate << std::endl;
        return DecodeResult::Success;
    }

    std::unique_ptr<DecoderState> m_state;
};
// --- End of decoder code ---


int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <path_to_mve_file>" << std::endl;
        return 1;
    }

    std::string filename = argv[1];
    std::ifstream file(filename, std::ios::binary);

    if (!file) {
        std::cerr << "Error: Cannot open file '" << filename << "'" << std::endl;
        return 1;
    }

    // We are skipping the 26-byte MVE file header for this example,
    // as our decoder is purely chunk-based. A full player would parse this first.
    file.seekg(26, std::ios::beg);

    MveDecoder decoder;
    int chunk_index = 0;

    while (file.peek() != EOF) {
        // 1. Read the chunk length (2 bytes, Little-Endian)
        char length_bytes[2];
        file.read(length_bytes, 2);
        if (!file) {
            std::cerr << "Error: Failed to read chunk length." << std::endl;
            break;
        }
        // This performs the Little-Endian conversion
        uint16_t chunk_length = static_cast<uint8_t>(length_bytes[0]) | 
                               (static_cast<uint8_t>(length_bytes[1]) << 8);

        // 2. Basic validation
        if (chunk_length < 3) {
            std::cerr << "Error: Invalid chunk length " << chunk_length 
                      << " at position " << file.tellg() << std::endl;
            break;
        }

        // 3. Read the entire chunk (including the length we just read) into a vector
        // The total data to read is the length, but we already read 2 bytes of it.
        std::vector<uint8_t> chunk_buffer(chunk_length);
        chunk_buffer[0] = length_bytes[0];
        chunk_buffer[1] = length_bytes[1];

        // Read the remaining part of the chunk (opcode + payload)
        file.read(reinterpret_cast<char*>(chunk_buffer.data() + 2), chunk_length - 2);
        if (!file) {
            std::cerr << "Error: Incomplete file or failed to read chunk payload." << std::endl;
            break;
        }
        
        std::cout << "Processing Chunk #" << chunk_index++
                  << ", Opcode=0x" << std::hex << static_cast<int>(chunk_buffer[2]) << std::dec
                  << ", Length=" << chunk_length << std::endl;

        // 4. Pass the complete chunk to the decoder
        DecodeResult result = decoder.DecodeChunk(chunk_buffer);

        // 5. Handle the result
        if (result == DecodeResult::EndOfStream) {
            std::cout << "End of Stream chunk found. Stopping." << std::endl;
            break;
        }
        if (result == DecodeResult::Error) {
            std::cerr << "A critical decoding error occurred. Stopping." << std::endl;
            break;
        }
    }

    std::cout << "\n--- Parsing Complete ---\n";
    const auto& final_state = decoder.GetState();
    std::cout << "Final Timing State: Delay=" << final_state.timing.delay
              << ", Rate=" << final_state.timing.rate << std::endl;
    
    // As a user, you can calculate the final FPS here
    if (final_state.timing.delay > 0) {
        double fps = static_cast<double>(final_state.timing.rate) / final_state.timing.delay;
        std::cout << "Implied FPS: " << fps << std::endl;
    }

    return 0;
}