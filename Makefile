CC = g++
CFLAGS = -Wall -I./src `pkg-config --cflags opencv4`
LIBS = -lopenal -lsndfile -lGL -lGLU -lglut `pkg-config --libs opencv4`

all: build/mixer

build/mixer: src/main.cpp src/wav_loader.hpp
	mkdir -p build
	$(CC) $(CFLAGS) src/main.cpp -o build/mixer $(LIBS)

clean:
	rm -rf build/
