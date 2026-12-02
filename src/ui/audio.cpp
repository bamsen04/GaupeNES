#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include "audio.h"

static const size_t BUFFER_SIZE = 16384;
static const size_t MAX_QUEUED = 4096;

Audio::Audio()
    : buffer(BUFFER_SIZE, 0.0f), mask(BUFFER_SIZE - 1), readPos(0), writePos(0), started(false)
{
}

Audio::~Audio()
{
    stop();
}

bool Audio::start(int sampleRate)
{
    if (started)
        return true;

    device = std::make_unique<ma_device>();

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = 1;
    config.sampleRate = static_cast<ma_uint32>(sampleRate);
    config.dataCallback = reinterpret_cast<ma_device_data_proc>(&Audio::callback);
    config.pUserData = this;

    if (ma_device_init(nullptr, &config, device.get()) != MA_SUCCESS)
    {
        device.reset();
        return false;
    }

    if (ma_device_start(device.get()) != MA_SUCCESS)
    {
        ma_device_uninit(device.get());
        device.reset();
        return false;
    }

    started = true;
    return true;
}

void Audio::stop()
{
    if (!started)
        return;

    ma_device_uninit(device.get());
    device.reset();
    started = false;
}

void Audio::push(float sample)
{
    size_t w = writePos.load(std::memory_order_relaxed);
    size_t r = readPos.load(std::memory_order_acquire);
    if (w - r >= MAX_QUEUED)
        return;

    if (sample > 1.0f)
        sample = 1.0f;
    else if (sample < -1.0f)
        sample = -1.0f;

    buffer[w & mask] = sample;
    writePos.store(w + 1, std::memory_order_release);
}

void Audio::callback(ma_device *device, void *output, const void *, unsigned int frames)
{
    static_cast<Audio *>(device->pUserData)->fill(static_cast<float *>(output), frames);
}

void Audio::fill(float *output, unsigned int frames)
{
    size_t r = readPos.load(std::memory_order_relaxed);
    size_t w = writePos.load(std::memory_order_acquire);

    for (unsigned int i = 0; i < frames; i++)
    {
        if (r != w)
        {
            lastSample = buffer[r & mask];
            r++;
        }
        output[i] = lastSample;
    }

    readPos.store(r, std::memory_order_release);
}
