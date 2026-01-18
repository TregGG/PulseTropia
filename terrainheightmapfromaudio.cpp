#include "terrainheightmapfromaudio.h"
#include <cmath>
#include <cstring>
#include <algorithm>

TerrainHeightMapFromAudio::TerrainHeightMapFromAudio()
{
    m_width = 0;
    m_height = 0;
    m_Smoothing = 0.90f; // GOOD default
}

TerrainHeightMapFromAudio::~TerrainHeightMapFromAudio() {}

bool TerrainHeightMapFromAudio::Initialize(int terrainWidth, int terrainHeight)
{
    m_width  = terrainWidth;
    m_height = terrainHeight;

    m_Current.resize(m_width * m_height, 0.0f);
    m_Target.resize(m_width * m_height, 0.0f);

    return true;
}

void TerrainHeightMapFromAudio::UpdateFromFFT(const float* spectrum, int bins)
{
    // 1️⃣ Scroll history (time axis = Z)
    for (int z = m_height - 1; z > 0; z--)
    {
        memcpy(
            &m_Target[z * m_width],
            &m_Current[(z - 1) * m_width],
            sizeof(float) * m_width
        );
    }

    // 2️⃣ Clear newest row
    memset(&m_Target[0], 0, sizeof(float) * m_width);

    int centerX = m_width / 2;

    const float BASE_GAIN   = 8.0f;
    const float HIGH_GAIN   = 1.0f;
    const float FREQ_CURVE  = 1.4f;

    for (int bin = 1; bin < bins; bin++)
    {
        float t = (float)bin / (float)(bins - 1);

        // 🔑 logarithmic frequency perception
        float logT = log10f(1.0f + 9.0f * t);

        int offset = (int)(logT * (m_width / 2));
        int xL = centerX - offset;
        int xR = centerX + offset;

        if (xL < 0 || xR >= m_width)
            continue;

        // Gain shaping
        float gain =
            (1.0f - t) * BASE_GAIN +
            t * HIGH_GAIN;

        float energy = powf(spectrum[bin], FREQ_CURVE);
        float height = energy * gain;

        // Frequency-dependent spread
        float spread = (1.0f - t) * 0.002f + 0.0003f;

        for (int dx = -12; dx <= 12; dx++)
        {
            float falloff = expf(-dx * dx * spread);

            if (xL + dx >= 0 && xL + dx < m_width)
                m_Target[xL + dx] += height * falloff;

            if (xR + dx >= 0 && xR + dx < m_width)
                m_Target[xR + dx] += height * falloff;
        }
    }


    // 4️⃣ Temporal smoothing (THIS is the magic)
    for (int i = 0; i < m_width * m_height; i++)
    {
        m_Current[i] =
            m_Current[i] * m_Smoothing +
            m_Target[i]  * (1.0f - m_Smoothing);
    }
}

const float* TerrainHeightMapFromAudio::GetHeightMap() const
{
    return m_Current.data();
}

int TerrainHeightMapFromAudio::GetWidth()  const { return m_width;  }
int TerrainHeightMapFromAudio::GetHeight() const { return m_height; }
