// MveDecoder.cpp
#include "MveDecoder.h"
#include "ByteReader.h" // from above
#include <iostream>

DecodeResult MveDecoder::DecodeChunk(MveOpcode opcode, const std::vector<uint8_t>& payload) {
    switch (opcode) {
        case MveOpcode::CreateTimer:
            return HandleCreateTimer(payload);
        case MveOpcode::EndOfStream:
            return DecodeResult::EndOfStream;
        // ... other cases
        default:
            return DecodeResult::Ignored; 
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