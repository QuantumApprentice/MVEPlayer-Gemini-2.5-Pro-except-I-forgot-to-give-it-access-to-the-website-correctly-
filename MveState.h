// MveState.h - The internal state of the decoder.
#include <cstdint>
#include <vector>

// Note: In a real implementation, palette and frame buffers would be here.
// For now, we only focus on what CreateTimer needs.
struct TimingState {
    uint16_t delay = 1;  // Default to non-zero to avoid division errors
    uint16_t rate = 30;  // A sane default
};

struct DecoderState {
    TimingState timing;
    // ... other state like palette, frame buffers, etc. would go here
};