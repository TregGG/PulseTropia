CXX = g++
CC  = gcc

CXXFLAGS = -std=c++17 -O2
CFLAGS   = -O2

LIBS = -lGL -lX11 -lm -lSDL2

OBJS = \
applicationclass.o \
cameraclass.o \
fontclass.o \
fontshaderclass.o \
fpsclass.o \
inputclass.o \
main.o \
openglclass.o \
positionclass.o \
shadermanagerclass.o \
systemclass.o \
terrainclass.o \
terrainshaderclass.o \
textclass.o \
textureclass.o \
timerclass.o \
userinterfaceclass.o \
zoneclass.o \
audiosystem.o \
audiofftanalyze.o \
terrainheightmapfromaudio.o \
kiss_fft.o \
kiss_fftr.o

client: $(OBJS)
	$(CXX) -o client $(OBJS) $(LIBS)

audio_compiler: tools/Audiocompiler/audio_compiler.cpp tools/Audiocompiler/minimp3.h
	$(CXX) $(CXXFLAGS) -o audio_compiler tools/Audiocompiler/audio_compiler.cpp

# -------- core engine --------
applicationclass.o: applicationclass.cpp
	$(CXX) $(CXXFLAGS) -c applicationclass.cpp

cameraclass.o: cameraclass.cpp
	$(CXX) $(CXXFLAGS) -c cameraclass.cpp

fontclass.o: fontclass.cpp
	$(CXX) $(CXXFLAGS) -c fontclass.cpp

fontshaderclass.o: fontshaderclass.cpp
	$(CXX) $(CXXFLAGS) -c fontshaderclass.cpp

fpsclass.o: fpsclass.cpp
	$(CXX) $(CXXFLAGS) -c fpsclass.cpp

inputclass.o: inputclass.cpp
	$(CXX) $(CXXFLAGS) -c inputclass.cpp

main.o: main.cpp
	$(CXX) $(CXXFLAGS) -c main.cpp

openglclass.o: openglclass.cpp
	$(CXX) $(CXXFLAGS) -c openglclass.cpp

positionclass.o: positionclass.cpp
	$(CXX) $(CXXFLAGS) -c positionclass.cpp

shadermanagerclass.o: shadermanagerclass.cpp
	$(CXX) $(CXXFLAGS) -c shadermanagerclass.cpp

systemclass.o: systemclass.cpp
	$(CXX) $(CXXFLAGS) -c systemclass.cpp

terrainclass.o: terrainclass.cpp
	$(CXX) $(CXXFLAGS) -c terrainclass.cpp

terrainshaderclass.o: terrainshaderclass.cpp
	$(CXX) $(CXXFLAGS) -c terrainshaderclass.cpp

textclass.o: textclass.cpp
	$(CXX) $(CXXFLAGS) -c textclass.cpp

textureclass.o: textureclass.cpp
	$(CXX) $(CXXFLAGS) -c textureclass.cpp

timerclass.o: timerclass.cpp
	$(CXX) $(CXXFLAGS) -c timerclass.cpp

userinterfaceclass.o: userinterfaceclass.cpp
	$(CXX) $(CXXFLAGS) -c userinterfaceclass.cpp

zoneclass.o: zoneclass.cpp
	$(CXX) $(CXXFLAGS) -c zoneclass.cpp

# -------- audio --------
audiosystem.o: audio/audiosystem.cpp
	$(CXX) $(CXXFLAGS) -c audio/audiosystem.cpp

audiofftanalyze.o: audio/audiofftanalyze.cpp
	$(CXX) $(CXXFLAGS) -c audio/audiofftanalyze.cpp

# -------- terrain/audio bridge --------
terrainheightmapfromaudio.o: terrainheightmapfromaudio.cpp
	$(CXX) $(CXXFLAGS) -c terrainheightmapfromaudio.cpp

# -------- KISS FFT (C code) --------
kiss_fft.o: external/kissfft/kiss_fft.c
	$(CC) $(CFLAGS) -c external/kissfft/kiss_fft.c

kiss_fftr.o: external/kissfft/kiss_fftr.c
	$(CC) $(CFLAGS) -c external/kissfft/kiss_fftr.c

clean:
	rm -f *.o audio/*.o client audio_compiler
