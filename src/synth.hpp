#ifndef SYNTH_H
#define SYNTH_H

#include <vector>
#include <cmath>
#include <AL/al.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Tạo âm thanh bíp ngắn làm tín hiệu bắt đầu video (Sync Signal)
ALuint generateBeep(float freq, float duration) {
    const int SAMPLE_RATE = 44100;
    int numSamples = (int)(duration * SAMPLE_RATE);
    std::vector<short> samples(numSamples);

    for (int i = 0; i < numSamples; i++) {
        samples[i] = (short)(20000 * sin(2.0 * M_PI * freq * i / SAMPLE_RATE));
    }

    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), samples.size() * sizeof(short), SAMPLE_RATE);
    return buffer;
}

#endif
