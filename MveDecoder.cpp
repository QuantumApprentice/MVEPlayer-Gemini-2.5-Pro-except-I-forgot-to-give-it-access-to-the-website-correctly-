// MveDecoder.cpp
#include "MveDecoder.h"
#include "ByteReader.h" // from above
#include <iostream>

DecodeResult MveDecoder::DecodeChunk(const std::vector<uint8_t>& chunkData) {
    if (chunkData.size() < 3) {
        // Not a valid chunk, cannot even read header
        return DecodeResult::Error;
    }

    // Per our spec, chunk length includes itself and opcode.
    // uint16_t length = (uint16_t)chunkData[0] | ((uint16_t)chunkData[1] << 8);
    // Let's assume the caller has already read the length and validated it.
    // We receive the opcode and payload.
    // A more robust design might take a stream object instead.

    auto opcode = static_cast<MveOpcode>(chunkData[2]);
    std::vector<uint8_t> payload(chunkData.begin() + 3, chunkData.end());

    switch (opcode) {
        case MveOpcode::CreateTimer:
            return HandleCreateTimer(payload);

        case MveOpcode::EndOfStream:
            return DecodeResult::EndOfStream;

        // ... other cases

        default:
            std::cout << "Warning: Unhandled Opcode 0x" << std::hex 
                      << static_cast<int>(opcode) << std::endl;
            return DecodeResult::Success; // Successfully ignored
    }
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