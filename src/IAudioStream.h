#pragma once
#include <stdint.h>

// Callback signature for when a buffer is full (TX) or empty (RX)
typedef void (*BufferCallback)(uint8_t* buffer);

class IAudioStream {
public:
    virtual ~IAudioStream() = default;
    virtual void init() = 0;
    virtual void start(BufferCallback callback) = 0;
    virtual void stop() = 0;
};