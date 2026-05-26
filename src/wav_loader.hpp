#ifndef WAV_LOADER_H
#define WAV_LOADER_H

#include <iostream>
#include <vector>
#include <sndfile.h>
#include <AL/al.h>

ALuint loadWav(const char* filename) {
    SF_INFO sfInfo;
    SNDFILE* sndFile = sf_open(filename, SFM_READ, &sfInfo);
    if (!sndFile) {
        std::cerr << "Lỗi: Không tìm thấy file SFX: " << filename << std::endl;
        return 0;
    }

    ALsizei numSamples = (ALsizei)(sfInfo.frames * sfInfo.channels);
    std::vector<short> samples(numSamples);
    sf_count_t readCount = sf_read_short(sndFile, samples.data(), numSamples);

    ALenum format = (sfInfo.channels == 1) ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;

    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, format, samples.data(), readCount * sizeof(short), sfInfo.samplerate);

    sf_close(sndFile);
    return buffer;
}

#endif
