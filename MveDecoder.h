// MveDecoder.h
#include <vector>
#include <cstdint>
#include <memory>
#include "MveState.h" // from above

// Opcodes defined for type safety and clarity
enum class MveOpcode : uint8_t {
    EndOfStream     = 0x00,
    EndOfFrame      = 0x01,
    DefinePalette   = 0x02,
    // ... other opcodes
    CreateTimer     = 0x08,
    // ...
    Unknown         = 0xFF
};

// Represents the outcome of decoding a single chunk
enum class DecodeResult {
    Success,
    EndOfStream,
    Error
};

class MveDecoder {
public:
    MveDecoder() : m_state(std::make_unique<DecoderState>()) {}

    // Main entry point: consumes a full chunk (header + payload)
    DecodeResult DecodeChunk(const std::vector<uint8_t>& chunkData);

    // Public accessor to the state (const to prevent mutation from outside)
    const DecoderState& GetState() const { return *m_state; }

private:
    // Chunk-specific handlers
    DecodeResult HandleCreateTimer(const std::vector<uint8_t>& payload);

    std::unique_ptr<DecoderState> m_state;
};

