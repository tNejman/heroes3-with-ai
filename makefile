all:
	tools/clang_format_all.sh
	cmake --build build
	build/bin/Heroes3App