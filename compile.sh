#!/bin/bash

if [ $1 == "-run" ];then

	rm -rf build-gnu

	mkdir build-gnu

	cmake . -B build-gnu -DCMAKE_INSTALL_PREFIX=$(pwd)/build-gnu 

	cmake --build build-gnu -j$(nproc)

	cmake --install build-gnu

	gcc main.c -o main -I/usr/include/libxml2  -I./build-gnu/include -L./build-gnu/lib -lrt -lcdr -lxml2 -lzip  
	
	./main  

 

elif [ $1 == "-build" ];then

	rm -rf build-gnu

	mkdir build-gnu

	cmake . -B build-gnu -DCMAKE_INSTALL_PREFIX=$(pwd)/build-gnu 

	cmake --build build-gnu -j$(nproc)

	cmake --install build-gnu
 
fi