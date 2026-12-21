# -*- cmake -*-

add_library(llimagej2coj STATIC)

target_sources(llimagej2coj PRIVATE llimagej2coj.cpp PUBLIC FILE_SET HEADERS FILES llimagej2coj.h)

target_link_libraries(llimagej2coj PRIVATE al::flags PUBLIC llimage llcommon ll::openjpeg)

include(OpenHTJ2K)
target_link_libraries(llimagej2coj PRIVATE ll::openhtj2k)

# Owner-requested local decoder comparison. Ordinary builds keep OpenHTJ2K.
include(PNJ2K)
if(AL_EXPERIMENTAL_PNJ2K)
  target_link_libraries(llimagej2coj PRIVATE ll::pnj2k)
else()
  target_compile_definitions(llimagej2coj PRIVATE AL_EXPERIMENTAL_PNJ2K=0)
endif()

target_precompile_headers(llimagej2coj REUSE_FROM llprecompiled)
