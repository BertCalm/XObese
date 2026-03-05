#include "PingPongDelay.h"
#include <cmath>
#include <cstring>
#include <algorithm>

namespace xobese {

void PingPongDelay::prepare(double sampleRate)
{
    sr = sampleRate;
    freeBuffers();
    bufferSize = (int)(sr * 2.0); // 2 seconds
    if (bufferSize > kMaxDelaySamples) bufferSize = kMaxDelaySamples;
    allocateBuffers();
    reset();
}

void PingPongDelay::allocateBuffers()
{
    bufferL = new float[bufferSize]();
    bufferR = new float[bufferSize]();
}

void PingPongDelay::freeBuffers()
{
    delete[] bufferL; bufferL = nullptr;
    delete[] bufferR; bufferR = nullptr;
}

void PingPongDelay::reset()
{
    if (bufferL) std::memset(bufferL, 0, sizeof(float) * bufferSize);
    if (bufferR) std::memset(bufferR, 0, sizeof(float) * bufferSize);
    writePos = 0;
    dampL = dampR = 0.0f;
}

void PingPongDelay::setDelayTime(float ms)
{
    delayMs = std::clamp(ms, 1.0f, 1000.0f);
    delaySamples = std::clamp((int)(delayMs * 0.001f * (float)sr), 1, bufferSize - 1);
}

void PingPongDelay::setFeedback(float fb)
{
    feedback = std::clamp(fb, 0.0f, 0.95f);
}

void PingPongDelay::setMix(float m)
{
    mix = std::clamp(m, 0.0f, 1.0f);
}

void PingPongDelay::setDamping(float d)
{
    damping = std::clamp(d, 0.0f, 1.0f);
}

void PingPongDelay::processStereo(float* left, float* right, int numSamples)
{
    if (mix <= 0.001f || bufferL == nullptr)
        return;

    float dampCoeff = damping * 0.7f; // 0-0.7 range for gentle rolloff

    for (int i = 0; i < numSamples; ++i) {
        int readPos = writePos - delaySamples;
        if (readPos < 0) readPos += bufferSize;

        float tapL = bufferL[readPos];
        float tapR = bufferR[readPos];

        // One-pole lowpass damping on feedback
        dampL += dampCoeff * (tapL - dampL);
        dampR += dampCoeff * (tapR - dampR);
        float fbL = tapL - dampCoeff * (tapL - dampL);
        float fbR = tapR - dampCoeff * (tapR - dampR);

        // Ping-pong: L input → R delay, R input → L delay (crossed feedback)
        bufferL[writePos] = left[i]  + fbR * feedback;
        bufferR[writePos] = right[i] + fbL * feedback;

        left[i]  += mix * tapL;
        right[i] += mix * tapR;

        writePos = (writePos + 1) % bufferSize;
    }
}

} // namespace xobese
