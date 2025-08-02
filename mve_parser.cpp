// mve_parser.cpp
#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <string>
#include <memory>
#include <stdexcept>
#include <cstring>  // For memcmp
#include <array>    // For safer signature arrays
#include "MveDecoder.h"

// NEW: Define the MVE file header structure.
// We use #pragma pack to ensure the compiler doesn't add padding bytes,
// so the struct's memory layout matches the file format byte-for-byte.
#pragma pack(push, 1)
struct MveHeaderLong {
    uint8_t  signature[20];
    uint16_t magic_word1;
    uint16_t magic_word2;
    uint16_t magic_word3;
};
#pragma pack(pop)
static_assert(sizeof(MveHeaderLong) == 26, "Long MVE Header size must be 26 bytes");

// NEW: Helper function to convert a 16-bit integer from Little-Endian (file)
// to the host machine's native byte order.
// On x86/x64 (Little-Endian), this does nothing. On a Big-Endian machine, it swaps bytes.
uint16_t little_to_host16(uint16_t val) {
    // Check for endianness using standard preprocessor macros
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    // If the host is Big-Endian, swap the bytes
    return (val >> 8) | (val << 8);
#else
    // If the host is Little-Endian (or unknown), assume no swap is needed
    return val;
#endif
}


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

    if (!file) {
        std::cerr << "Error: Failed to read MVE header (file is likely too small)." << std::endl;
        return 1;
    }

    // --- Validate Long Header Format ---
    const std::array<uint8_t, 20> expected_signature = {
        'I','n','t','e','r','p','l','a','y',' ','M','V','E',' ','F','i','l','e', 0x1A, 0x00
    };
    
    MveHeaderLong header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));

    if (file.gcount() != sizeof(header)) {
        std::cerr << "Error: File is too small to contain a valid MVE header." << std::endl;
        return 1;
    }
    
    if (memcmp(header.signature, expected_signature.data(), expected_signature.size()) != 0) {
        std::cerr << "Error: Invalid MVE signature. This is not a valid Interplay MVE file." << std::endl;
        return 1;
    }

    std::cout << "--- Detected Long MVE Header Format ---\n";
    std::cout << "Signature: VALID\n";
    std::cout << "Magic Words: 0x" << std::hex << little_to_host16(header.magic_word1)
                << " 0x" << little_to_host16(header.magic_word2)
                << " 0x" << little_to_host16(header.magic_word3) << std::dec << std::endl;
    std::cout << "---------------------------------------\n\n";

    // --- The chunk parsing loop now starts after the header ---
    // The file stream is already positioned correctly after the read.

    // A complete player would now use header.frame_width and header.frame_height
    // to initialize the decoder's state (e.g., allocate frame buffers).
    // For now, our simple decoder doesn't need this initialization.
    MveDecoder decoder;
    int chunk_index = 0;

    // This loop structure is more robust. It continues as long as we can successfully read a chunk header.
    while (true) {
        uint16_t chunk_length_le;
        file.read(reinterpret_cast<char*>(&chunk_length_le), sizeof(chunk_length_le));
        
        // The most reliable way to check for end-of-file is to see if the read failed.
        if (!file) {
            // This is a clean break at the end of the file, not an error.
            break;
        }

        uint8_t opcode_val;
        file.read(reinterpret_cast<char*>(&opcode_val), sizeof(opcode_val));
        if (!file) {
            std::cerr << "Error: Truncated file. Found chunk length but no opcode." << std::endl;
            break;
        }

        uint16_t chunk_length = little_to_host16(chunk_length_le);

        if (chunk_length < 3) {
            std::cerr << "Error: Invalid chunk length " << chunk_length 
                    << " at position " << (static_cast<long>(file.tellg()) - 3) << std::endl;
            break;
        }

        uint32_t payload_size = chunk_length - 3;
        std::vector<uint8_t> payload_buffer(payload_size);
        if (payload_size > 0) {
            file.read(reinterpret_cast<char*>(payload_buffer.data()), payload_size);
            if (file.gcount() != payload_size) {
                std::cerr << "Error: Incomplete chunk payload for opcode 0x" << std::hex 
                        << static_cast<int>(opcode_val) << std::dec << std::endl;
                break;
            }
        }

        auto opcode = static_cast<MveOpcode>(opcode_val);
        std::cout << "Processing Chunk #" << chunk_index++
                << ", Opcode=0x" << std::hex << static_cast<int>(opcode) << std::dec
                << ", Length=" << chunk_length << std::endl;
        
        DecodeResult result = decoder.DecodeChunk(opcode, payload_buffer);

        if (result == DecodeResult::EndOfStream) {
            std::cout << "EndOfStream chunk found. Stopping." << std::endl;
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