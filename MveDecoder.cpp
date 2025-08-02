// MveDecoder.cpp
#include "MveDecoder.h"
#include "ByteReader.h" // from above
#include <iostream>

// In MveDecoder.cpp

DecodeResult MveDecoder::DecodeChunk(MveOpcode opcode, uint16_t chunk_length, std::ifstream& file) {
    // Record the starting position of the payload
    std::streampos payload_start_pos = file.tellg();

    DecodeResult result = DecodeResult::Success;

    switch (opcode) {
        case MveOpcode::DefinePalette:
            result = HandleDefinePalette(file);
            break;

        case MveOpcode::CreateTimer: {
            // For simple chunks, we can still read into a buffer first
            uint32_t payload_size = chunk_length - 3;
            std::vector<uint8_t> payload(payload_size);
            file.read(reinterpret_cast<char*>(payload.data()), payload_size);
            if (!file) return DecodeResult::Error;
            result = HandleCreateTimer(payload);
            break;
        }

        // ... other cases
        
        default:
            result = DecodeResult::Ignored;
            break;
    }

    // After handling the chunk, ensure the stream is at the correct position for the next one.
    // This is the critical step that was missing.
    // We seek to the start of the payload + the size of the payload.
    // The payload size is the total chunk length minus its own header (length + opcode).
    file.seekg(payload_start_pos + static_cast<std::streamoff>(chunk_length - 3));

    if (!file) {
        std::cerr << "Error: Failed to seek to the end of chunk for opcode 0x" 
                  << std::hex << static_cast<int>(opcode) << std::dec << std::endl;
        return DecodeResult::Error;
    }

    return result;
}

DecodeResult MveDecoder::HandleCreateTimer(const std::vector<uint8_t>& payload) {
    // Assumption: Payload must be at least 4 bytes for delay and rate.
    if (payload.size() < 4) {
        std::cerr << "Error: CreateTimer chunk has insufficient data." << std::endl;
        return DecodeResult::Error;
    }

    try {
        ByteReader reader(payload);
        m_state->timing.delay = reader.ReadUInt16();
        m_state->timing.rate = reader.ReadUInt16();

        // Prevent division by zero if the file is malformed.
        if (m_state->timing.rate == 0) {
            std::cerr << "Warning: CreateTimer chunk has a rate of 0. Clamping to 1." << std::endl;
            m_state->timing.rate = 1;
        }

    } catch (const std::out_of_range& e) {
        // This should not happen with our size check, but it's good practice.
        std::cerr << "Error parsing CreateTimer: " << e.what() << std::endl;
        return DecodeResult::Error;
    }

    return DecodeResult::Success;
}