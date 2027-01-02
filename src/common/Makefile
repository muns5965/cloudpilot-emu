-include ../Makefile.local

CFLAGS_COMMON = -Wextra -Wall -Wno-unused-parameter
STD_C = -std=gnu99
INCLUDE = -I.

SOURCE_C = 							\
	zip/miniz.c 					\
	zip/zip.c

SOURCE_CXX = 						\
	CardImage.cpp 					\
	CardVolume.cpp 					\
	CPCrc.cpp 						\
	GunzipContext.cpp 				\
	GzipContext.cpp 				\
	CreateZipContext.cpp 			\
	ZipfileWalker.cpp 				\
	FileUtil.cpp 					\
	Logging.cpp						\
	encoding.cpp					\
	md5.cpp							\
	rom_info5.cpp					\
	vz90_pv_image.cpp				\
	vz90_builder.cpp				\
	session/rle.cpp					\
	session/session_file5.cpp		\
	savestate/Chunk.cpp				\
	savestate/ChunkProbe.cpp

SOURCE_C_NATIVE = $(SOURCE_C)
SOURCE_CXX_NATIVE = 				\
	$(SOURCE_CXX)					\
	Cli.cpp

SOURCE_C_EMCC = $(SOURCE_C)
SOURCE_CXX_EMCC = $(SOURCE_CXX)

SOURCE_C_TEST = $(SOURCE_C)
SOURCE_CXX_TEST = 					\
	$(SOURCE_CXX) 					\
	test/Crc.cpp 					\
	test/GunzipContext.cpp 			\
	test/GzipContext.cpp			\
	test/SaveChunkHelper.cpp		\
	test/LoadChunkHelper.cpp		\
	test/Savestate.cpp				\
	test/SavestateChunk.cpp			\
	test/SavestateChunkProbe.cpp	\
	test/SavestateLoader.cpp		\
	test/SavestateProbe.cpp			\
	test/Encoding.cpp				\
	test/main.cpp

LIBRARY_NATIVE = libcommon.a
LIBRARY_EMCC = libcommon-wasm.a
BINARY_TEST = test/test

# The CellVic build keeps its own objects and library apart from the usual ones.
ifeq ($(CELLVIC),1)
SOURCE_CXX_NATIVE = $(SOURCE_CXX)
LIBRARY_NATIVE = libcommon-cellvic.a
BUILDDIR_NATIVE = .build-cellvic
LIBRARY_EMCC = libcommon-cellvic-wasm.a
BUILDDIR_EMCC = .build-cellvic-emcc
DEPDIR_EMCC = .deps-cellvic-emcc
endif

include ../Makefile.common

bin: $(LIBRARY_NATIVE)

emscripten: $(LIBRARY_EMCC)

test: $(BINARY_TEST)
	$(BINARY_TEST)

.PHONY: bin emscripten clean test