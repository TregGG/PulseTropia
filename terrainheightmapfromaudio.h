#pragma once

#include <vector>

class TerrainHeightMapFromAudio
{
public:
    TerrainHeightMapFromAudio();
    ~TerrainHeightMapFromAudio();

    bool Initialize(int terrainWidth, int terrainHeight);

    // Call once per frame
    void UpdateFromFFT(const float* spectrum, int spectrumSize);

    // Read-only access
    const float* GetHeightMap() const;

    int GetWidth()  const;
    int GetHeight() const;

private:
    int m_width;
    int m_height;
    std::vector<float> m_Current;   // smoothed
    std::vector<float> m_Target;    // new FFT result
    float m_Smoothing = 0.85f;      // 0 = instant, 0.95 = very smooth


    float* m_heightMap;

    void ClearHeightMap();
};
