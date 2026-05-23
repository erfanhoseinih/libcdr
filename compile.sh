#!/bin/bash

if [ $1 == "-run" ];then

	# sudo rm -rf build-gnu

	# mkdir build-gnu

	# cmake . -B build-gnu -DCMAKE_INSTALL_PREFIX="${PWD}/build-gnu" 

	cmake --build build-gnu -j$(nproc) 

	sudo cmake --install build-gnu 

	./build-gnu/cdr_test
 
	gcc -O3  main.c -o main -L./miniz/build -I"${PWD}/include" -L"${PWD}/build-gnu" -lrt -lcdr -lminiz -lm
	
	sudo ./main  

 

elif [ $1 == "-build" ];then

	rm -rf build-gnu

	mkdir build-gnu

	cmake . -B build-gnu -DCMAKE_INSTALL_PREFIX=$(pwd)/build-gnu 

	cmake --build build-gnu -j$(nproc)

	cmake --install build-gnu
 
fi