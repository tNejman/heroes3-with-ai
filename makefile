all:
	cmake --preset=CI-gcc-ninja-lld
	cmake --build build
	build/bin/Heroes3App