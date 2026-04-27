#pragma once
#include "IAudioStream.h"
#include <Arduino.h>

class AudioSampler : public IAudioStream
{
private:
    BufferCallback callback;

public:
    void init() override;
    void start(BufferCallback cb) override;
    void stop() override;
    static void handleInterrupt();
};

class AudioPlayer : public IAudioStream {
private:
    BufferCallback callback;
public:
    void init() override;
    void start(BufferCallback cb) override;
    void stop() override;
    static void handleInterrupt();
};