#pragma once

#include <vector>

extern "C" {
    #include "../external/kissfft/kiss_fft.h"
    #include "../external/kissfft/kiss_fftr.h"
}

constexpr int FFT_SIZE = 1024;
constexpr int FFT_BINS = FFT_SIZE / 2;
constexpr float SMOOTHING = 0.85f;


class AudioFFTAnalyzer
{
public:
    AudioFFTAnalyzer();
    ~AudioFFTAnalyzer();

    // Call once
    bool Initialize();

    // Feed audio samples (mono, -1..1)
    void ProcessSamples(const float* samples, int count);

    // Call once per frame
    void UpdateFFT();

    void GetLogSpectrum(float* outBins, int outCount) const;

    // Get final spectrum (size = FFT_BINS)
    const float* GetSpectrum() const;

private:
    void ApplyHannWindow(float* buffer);

private:
    kiss_fftr_cfg m_FftCfg;

    float m_InputBuffer[FFT_SIZE];
    kiss_fft_cpx m_FftOutput[FFT_BINS + 1];

    float m_Magnitude[FFT_BINS];
    float m_Smoothed[FFT_BINS];

    int m_WriteCursor;
};
