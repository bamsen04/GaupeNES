#pragma once
#include <atomic>
#include <cstddef>
#include <memory>
#include <vector>

struct ma_device;

class Audio
{
public:
    Audio();
    ~Audio();

    bool start(int sampleRate);
    void stop();
    void push(float sample);

private:
    static void callback(ma_device *device, void *output, const void *input, unsigned int frames);
    void fill(float *output, unsigned int frames);

    std::unique_ptr<ma_device> device;
    std::vector<float> buffer;
    size_t mask;
    std::atomic<size_t> readPos;
    std::atomic<size_t> writePos;
    bool started;
    float lastSample = 0.0f;
};
