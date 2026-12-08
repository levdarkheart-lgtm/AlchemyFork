# -*- cmake -*-

add_library(llimagej2coj STATIC)

target_sources(llimagej2coj PRIVATE llimagej2coj.cpp PUBLIC FILE_SET HEADERS FILES llimagej2coj.h)

target_link_libraries(llimagej2coj PRIVATE al::flags PUBLIC llimage llcommon ll::openjpeg)

include(OpenHTJ2K)
target_link_libraries(llimagej2coj PRIVATE ll::openhtj2k)
get_target_property(openht_pixel_id ll::openhtj2k AL_PIXEL_DECODER_ID)
if(NOT openht_pixel_id)
  message(FATAL_ERROR "Prepared texture identity requires the verified OpenHTJ2K revision/archive")
endif()
target_compile_definitions(llimagej2coj PRIVATE AL_OPENHTJ2K_PIXEL_ID="${openht_pixel_id}")

target_precompile_headers(llimagej2coj REUSE_FROM llprecompiled)
