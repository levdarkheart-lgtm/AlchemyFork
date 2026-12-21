# -*- cmake -*-

add_library(llimage STATIC)

target_sources(
  llimage
  PRIVATE
    alj2clayout.cpp
    llimagebmp.cpp
    llimage.cpp
    llimagedimensionsinfo.cpp
    llimagedxt.cpp
    llimagefilter.cpp
    llimagej2c.cpp
    llimagejpeg.cpp
    llimagepng.cpp
    llimagetga.cpp
    llimagewebp.cpp
    llimageavif.cpp
    llimageworker.cpp
    llpngwrapper.cpp
)

target_sources(
  llimage
  PUBLIC
    FILE_SET HEADERS
      FILES
        alimagedecodeestimate.h
        alimagedecodescheduler.h
        alj2clayout.h
        llimage.h
        llimagebmp.h
        llimagedimensionsinfo.h
        llimagedxt.h
        llimagefilter.h
        llimagej2c.h
        llimagejpeg.h
        llimagepng.h
        llimagetga.h
        llimagewebp.h
        llimageavif.h
        llimageworker.h
        llmapimagetype.h
        llpngwrapper.h
)

target_link_libraries(llimage PRIVATE al::flags)
target_link_libraries(llimage PUBLIC llimagej2coj)

target_link_libraries(
  llimage
  PUBLIC llfilesystem llmath llcommon ll::libwebp ll::libavif ll::libpng ll::libjpeg
)

target_precompile_headers(llimage REUSE_FROM llprecompiled)

# Add tests
if(AL_BUILD_TESTS)
  # It stubs the image classes the library defines, so it compiles the one
  # file it tests instead of linking the library.
  al_add_test_binary(
    llimageworker_test
    PROJECT llimage
    SOURCES tests/llimageworker_test.cpp
    UNIT llimageworker.cpp
    LIBRARIES llmath llcommon
  )

  # The library itself: the locks images are read and written under, and the
  # J2C codestream layout and the byte targets it gives.
  al_add_test_binary(
    llimage_tests
    PROJECT llimage
    SOURCES tests/llimage_test.cpp tests/alj2clayout_test.cpp tests/alimagedecodescheduler_test.cpp tests/alopenhtj2k_test.cpp
    BENCH_SOURCES tests/alg1decode_corpus_test.cpp
    LIBRARIES llimage ll::openjpeg
  )
  if(AL_EXPERIMENTAL_PNJ2K)
    # Startup decoder selection is immutable; keep this out of the OpenHT suite.
    al_add_test_binary(
      alpnj2k_test
      PROJECT llimage
      SOURCES tests/alpnj2k_test.cpp
      LIBRARIES llimage ll::openjpeg ll::openhtj2k
    )
  endif()
endif()
