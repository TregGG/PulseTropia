////////////////////////////////////////////////////////////////////////////////
// Filename: zoneclass.cpp
////////////////////////////////////////////////////////////////////////////////
#include "zoneclass.h"
#include "audio/audiofftanalyze.h"
#include "audio/audiosystem.h"
#include "terrainheightmapfromaudio.h"
#include <algorithm>
#include <cmath>

ZoneClass::ZoneClass()
{
    m_Camera = 0;
    m_Position = 0;
    m_Terrain = 0;
    m_FFTAnalyzer = 0;
    m_AudioSystem = 0;
    m_HeightMapGen = 0;
}

ZoneClass::ZoneClass(const ZoneClass& other) {}
ZoneClass::~ZoneClass() {}

bool ZoneClass::Initialize(OpenGLClass* OpenGL)
{
    char configFilename[256];
    bool result;

    // Camera
    m_Camera = new CameraClass;
    m_Camera->SetPosition(128.0f, 40.0f, -128.0f);
    m_Camera->SetRotation(45.0f, 0.0f, 0.0f);
    m_Camera->Render();
    m_Camera->RenderBaseViewMatrix();

    // Position
    m_Position = new PositionClass;
    m_Position->SetPosition(128.0f, 10.0f, -10.0f);
    m_Position->SetRotation(0.0f, 0.0f, 0.0f);

    // Audio
    m_FFTAnalyzer = new AudioFFTAnalyzer;
    m_FFTAnalyzer->Initialize();

    m_AudioSystem = new AudioSystemClass;
    m_AudioSystem->Initialize("data/music.wav");

    // Heightmap generator (FFT → height values)
    m_HeightMapGen = new TerrainHeightMapFromAudio;
    m_HeightMapGen->Initialize(258, 258);

    // Terrain
    m_Terrain = new TerrainClass;
    strcpy(configFilename, "data/setup.txt");

    result = m_Terrain->Initialize(OpenGL, configFilename);
    if (!result)
    {
        cout << "Error: Could not initialize terrain." << endl;
        return false;
    }

    return true;
}

void ZoneClass::Shutdown()
{
    if (m_Terrain)
    {
        m_Terrain->Shutdown();
        delete m_Terrain;
        m_Terrain = 0;
    }

    if (m_Position)
    {
        delete m_Position;
        m_Position = 0;
    }

    if (m_Camera)
    {
        delete m_Camera;
        m_Camera = 0;
    }

    if (m_FFTAnalyzer)
    {
        delete m_FFTAnalyzer;
        m_FFTAnalyzer = 0;
    }

    if (m_AudioSystem)
    {
        delete m_AudioSystem;
        m_AudioSystem = 0;
    }

    if (m_HeightMapGen)
    {
        delete m_HeightMapGen;
        m_HeightMapGen = 0;
    }
}

bool ZoneClass::Frame(
    OpenGLClass* OpenGL,
    ShaderManagerClass* ShaderManager,
    FontClass* Font,
    UserInterfaceClass* UserInterface,
    InputClass* Input,
    float frameTime)
{
    // ------------------ TIME (ACCUMULATED) ------------------
    static double time = 0.0;
    time += frameTime;
    float t = (float)time;

    // ------------------ AUDIO ------------------
    float samples[1024];
    m_AudioSystem->GetSamples(samples, 1024);

    m_FFTAnalyzer->ProcessSamples(samples, 1024);
    m_FFTAnalyzer->UpdateFFT();

    float spectrum[128];
    m_FFTAnalyzer->GetLogSpectrum(spectrum, 128);

    // ------------------ FFT BANDS ------------------
    float bass = 0, lowMid = 0, highMid = 0, high = 0;

    for (int i = 0; i < 8; i++)      bass += spectrum[i];
    for (int i = 8; i < 32; i++)     lowMid += spectrum[i];
    for (int i = 32; i < 80; i++)    highMid += spectrum[i];
    for (int i = 80; i < 128; i++)   high += spectrum[i];

    bass /= 8.0f;
    lowMid /= 24.0f;
    highMid /= 48.0f;
    high /= 48.0f;

    // ------------------ FFT SMOOTHING ------------------
    static float sbass = 0, slowMid = 0, shighMid = 0, shigh = 0;
    const float SMOOTH = 0.9f;

    sbass    = sbass    * SMOOTH + bass    * (1.0f - SMOOTH);
    slowMid  = slowMid  * SMOOTH + lowMid  * (1.0f - SMOOTH);
    shighMid = shighMid * SMOOTH + highMid * (1.0f - SMOOTH);
    shigh    = shigh    * SMOOTH + high    * (1.0f - SMOOTH);

    // ------------------ TERRAIN DEFORMATION ------------------
    int W = m_HeightMapGen->GetWidth();
    int H = m_HeightMapGen->GetHeight();

    const float BASS_SCALE    = 40.0f;
    const float LOWMID_SCALE  = 15.0f;
    const float HIGHMID_SCALE = 6.0f;
    const float HIGH_SCALE    = 2.0f;

    for (int z = 0; z < H; z++)
    {
        for (int x = 0; x < W; x++)
        {
            float nx = (float)x / (float)W;
            float nz = (float)z / (float)H;

            // radial falloff
            float dx = nx - 0.5f;
            float dz = nz - 0.5f;
            float dist = sqrtf(dx * dx + dz * dz);
            float falloff = 1.0f - std::clamp(dist * 1.5f, 0.0f, 1.0f);

            float base = m_Terrain->GetBaseHeight(z * W + x);

                        float mountainMask =
                sinf(nx * 2.0f) *
                sinf(nz * 2.0f) *
                falloff;

            float hillMask =
                sinf(nx * 8.0f) *
                sinf(nz * 8.0f);

            float detailMask =
                sinf(nx * 32.0f + nz * 17.0f);

            float rippleMask =
                sinf(nx * 128.0f);
            float mountain =
                sbass *
                BASS_SCALE *
                mountainMask;

            float hills =
                slowMid *
                LOWMID_SCALE *
                hillMask *
                sinf(t * 0.5f);          // slow motion only

            float detail =
                shighMid *
                HIGHMID_SCALE *
                detailMask *
                sinf(t * 2.0f);          // faster

            float ripples =
                shigh *
                HIGH_SCALE *
                rippleMask *
                sinf(t * 6.0f);          // very fast
            float finalHeight =
                base +
                mountain +
                hills +
                detail +
                ripples;
                    
            finalHeight = std::clamp(
                finalHeight,
                base - 40.0f,
                base + 80.0f
            );
            m_Terrain->SetHeightAt(x, z, finalHeight);
        }
    }

    m_Terrain->UpdateVertexBuffer();

    // ------------------ INPUT / CAMERA ------------------
    HandleMovementInput(Input, frameTime);

    float posX, posY, posZ, rotX, rotY, rotZ;
    m_Position->GetPosition(posX, posY, posZ);
    m_Position->GetRotation(rotX, rotY, rotZ);
    UserInterface->UpdatePositonStrings(Font, posX, posY, posZ, rotX, rotY, rotZ);

    return Render(OpenGL, ShaderManager, Font, UserInterface);
}

bool ZoneClass::Render(
    OpenGLClass* OpenGL,
    ShaderManagerClass* ShaderManager,
    FontClass* Font,
    UserInterfaceClass* UserInterface)
{
    float worldMatrix[16], viewMatrix[16], projectionMatrix[16];
    float baseViewMatrix[16], orthoMatrix[16];

    OpenGL->GetWorldMatrix(worldMatrix);
    m_Camera->GetViewMatrix(viewMatrix);
    OpenGL->GetProjectionMatrix(projectionMatrix);
    m_Camera->GetBaseViewMatrix(baseViewMatrix);
    OpenGL->GetOrthoMatrix(orthoMatrix);

    OpenGL->BeginScene(0, 0, 0, 1);
    OpenGL->EnableWireframe();

    ShaderManager->RenderTerrainShader(worldMatrix, viewMatrix, projectionMatrix);
    m_Terrain->Render();

    OpenGL->DisableWireframe();

    OpenGL->TurnZBufferOff();
    UserInterface->Render(OpenGL, ShaderManager, Font,
                          worldMatrix, baseViewMatrix, orthoMatrix);
    OpenGL->TurnZBufferOn();

    OpenGL->EndScene();
    return true;
}

void ZoneClass::HandleMovementInput(InputClass* Input, float frameTime)
{
    m_Position->SetFrameTime(frameTime);

    m_Position->TurnLeft(Input->IsLeftPressed());
    m_Position->TurnRight(Input->IsRightPressed());
    m_Position->MoveForward(Input->IsUpPressed());
    m_Position->MoveBackward(Input->IsDownPressed());
    m_Position->MoveUpward(Input->IsAPressed());
    m_Position->MoveDownward(Input->IsZPressed());
    m_Position->LookUpward(Input->IsPgUpPressed());
    m_Position->LookDownward(Input->IsPgDownPressed());

    float x, y, z, rx, ry, rz;
    m_Position->GetPosition(x, y, z);
    m_Position->GetRotation(rx, ry, rz);

    m_Camera->SetPosition(x, y, z);
    m_Camera->SetRotation(rx, ry, rz);
    m_Camera->Render();
}
