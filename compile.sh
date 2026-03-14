#!/bin/bash

if [ $1 == "-run" ];then


gcc main.c -o main -I/usr/include/libxml2  -I./build-gnu/include -L./build-gnu/lib -lzip -lcdr -lxml2  
 
./main  

elif [ $1 == "-run2" ];then


gcc main2.c -o main -I/usr/include/libxml2  -I./build-gnu/include -L./build-gnu/lib -lzip -lcdr -lxml2  $(pkg-config --cflags --libs sdl2 SDL2_ttf) 
 
./main  


elif [ $1 == "-build" ];then

	rm -rf build-gnu

	mkdir build-gnu

	cmake . -B build-gnu -DCMAKE_INSTALL_PREFIX=$(pwd)/build-gnu 

	cmake --build build-gnu -j$(nproc)

	cmake --install build-gnu
 
fi