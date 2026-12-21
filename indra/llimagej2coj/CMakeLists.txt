# -*- cmake -*-

add_library(llimagej2coj STATIC)

target_sources(llimagej2coj PRIVATE llimagej2coj.cpp PUBLIC FILE_SET HEADERS FILES llimagej2coj.h)

target_link_libraries(llimagej2coj PRIVATE al::flags PUBLIC llimage llcommon ll::openjpeg)

# Required production pixel decoder; OpenJPEG remains header parsing/encoding.
include(PNJ2K)
target_link_libraries(llimagej2coj PRIVATE ll::pnj2k)

target_precompile_headers(llimagej2coj REUSE_FROM llprecompiled)
