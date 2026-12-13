vcpkg_check_linkage(ONLY_STATIC_LIBRARY)

# The registry port downloads tag v1.0.0 from bitbucket.org/jpommier/pffft.
# Bitbucket removed that repository in December 2026 and the archive now
# answers HTTP 410 (microsoft/vcpkg#55631), so a bootstrap without a warm
# binary cache cannot build webrtc's pffft dependency.
#
# This overlay keeps the registry recipe and changes only where the source
# comes from: the same upstream commit that tag v1.0.0 names, fetched from a
# public Git mirror by its full commit id. A Git commit id is derived from
# the content, so the mirror cannot serve different files under it, and its
# pffft.c is blob ad905fd, the file the registry patch below was written
# against. Remove this overlay once the vcpkg baseline has a working port.
vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO bungee-audio-stretch/pffft
    REF 02fe7715a5bf8bfd914681c53429600f94e0f536
    SHA512 802e1a961da1771c8e30ccc7d73820d9210aa2bdc2c1643c11a4e542b21d6d8a62250a7017836ec7abf1f443f926af492109fcb20a76392c556014be91d996be
    PATCHES
        fix-invalid-command.patch
)

file(COPY "${CMAKE_CURRENT_LIST_DIR}/CMakeLists.txt" DESTINATION "${SOURCE_PATH}")

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS_DEBUG
        -DDISABLE_INSTALL_HEADERS=ON
)

vcpkg_cmake_install()
vcpkg_cmake_config_fixup()

file(COPY "${CMAKE_CURRENT_LIST_DIR}/copyright" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
