# Required production CPU texture pixel decoder; no runtime decoder selection.
include_guard(GLOBAL)
if(NOT APPLE OR NOT CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
  message(FATAL_ERROR "PNJ2K requires native macOS ARM64")
endif()
if(AL_USE_KDU)
  message(FATAL_ERROR "PNJ2K pixel decoding requires the open-source JPEG2000 header/encoding implementation")
endif()
set(AL_PNJ2K_SOURCE_DIR "" CACHE PATH "Clean pinned PNJ2K source checkout")
set(AL_PNJ2K_LIBRARY "" CACHE FILEPATH "ARM64 Release PNJ2K static archive")
set(AL_PNJ2K_BUILD_RECEIPT "" CACHE FILEPATH "Receipt from tools/metal/build_pnj2k.sh")
foreach(path AL_PNJ2K_SOURCE_DIR AL_PNJ2K_LIBRARY AL_PNJ2K_BUILD_RECEIPT)
  if(NOT IS_ABSOLUTE "${${path}}" OR NOT EXISTS "${${path}}" OR
      (IS_DIRECTORY "${${path}}" AND NOT path STREQUAL "AL_PNJ2K_SOURCE_DIR"))
    message(FATAL_ERROR "${path} must name the explicit existing PNJ2K dependency")
  endif()
endforeach()
execute_process(COMMAND git -C "${AL_PNJ2K_SOURCE_DIR}" rev-parse HEAD
  RESULT_VARIABLE pnj_git_result OUTPUT_VARIABLE pnj_revision OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT pnj_git_result EQUAL 0 OR NOT pnj_revision STREQUAL "79ea20a8f5e14b0086538a2f9615972b3724b388")
  message(FATAL_ERROR "PNJ2K requires the reviewed pinned 0.3.0 source revision")
endif()
execute_process(COMMAND git -C "${AL_PNJ2K_SOURCE_DIR}" status --porcelain --untracked-files=all
  RESULT_VARIABLE pnj_status_result OUTPUT_VARIABLE pnj_status OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT pnj_status_result EQUAL 0 OR NOT pnj_status STREQUAL "")
  message(FATAL_ERROR "PNJ2K source checkout must be entirely clean at the pinned revision")
endif()
set(pnj_header "${AL_PNJ2K_SOURCE_DIR}/crates/pnj2k-capi/include/pnj2k.h")
if(NOT EXISTS "${pnj_header}")
  message(FATAL_ERROR "PNJ2K checked-in ABI header is missing")
endif()
file(READ "${pnj_header}" pnj_header_text)
if(NOT pnj_header_text MATCHES "#define PNJ2K_ABI_VERSION 7(\n|\r)")
  message(FATAL_ERROR "PNJ2K requires the reviewed C ABI7 header")
endif()
file(SHA256 "${AL_PNJ2K_LIBRARY}" pnj_archive_sha256)
file(SHA256 "${pnj_header}" pnj_header_sha256)
file(SHA256 "${AL_PNJ2K_SOURCE_DIR}/Cargo.lock" pnj_lock_sha256)
file(SHA256 "${AL_PNJ2K_SOURCE_DIR}/LICENSE-MIT" pnj_mit_sha256)
file(SHA256 "${AL_PNJ2K_SOURCE_DIR}/LICENSE-APACHE" pnj_apache_sha256)
file(READ "${AL_PNJ2K_BUILD_RECEIPT}" pnj_receipt)
foreach(field schema_version source_revision source_clean success architecture target configuration deployment_target source_dir library_path library_sha256 header_sha256 cargo_lock_sha256 version abi_version crate_type cpu_tuning features native_static_libs rustc_release cargo_release license_mit_sha256 license_apache_sha256)
  string(JSON pnj_receipt_${field} ERROR_VARIABLE pnj_error GET "${pnj_receipt}" "${field}")
  if(pnj_error)
    message(FATAL_ERROR "PNJ2K build receipt has an invalid or missing ${field}")
  endif()
endforeach()
string(JSON pnj_clean_type TYPE "${pnj_receipt}" source_clean)
string(JSON pnj_success_type TYPE "${pnj_receipt}" success)
string(JSON pnj_features_type TYPE "${pnj_receipt}" features)
string(JSON pnj_native_type TYPE "${pnj_receipt}" native_static_libs)
string(JSON pnj_features_length LENGTH "${pnj_receipt}" features)
string(JSON pnj_native_length LENGTH "${pnj_receipt}" native_static_libs)
file(REAL_PATH "${AL_PNJ2K_SOURCE_DIR}" pnj_source_real)
file(REAL_PATH "${AL_PNJ2K_LIBRARY}" pnj_library_real)
if(NOT pnj_receipt_schema_version STREQUAL "1" OR
    NOT pnj_receipt_source_revision STREQUAL pnj_revision OR
    NOT pnj_clean_type STREQUAL "BOOLEAN" OR NOT pnj_receipt_source_clean OR
    NOT pnj_success_type STREQUAL "BOOLEAN" OR NOT pnj_receipt_success OR
    NOT pnj_receipt_architecture STREQUAL "arm64" OR
    NOT pnj_receipt_target STREQUAL "aarch64-apple-darwin" OR
    NOT pnj_receipt_configuration STREQUAL "Release" OR
    NOT pnj_receipt_deployment_target STREQUAL "26.0" OR
    NOT pnj_receipt_version STREQUAL "0.3.0" OR NOT pnj_receipt_abi_version STREQUAL "7" OR
    NOT pnj_receipt_crate_type STREQUAL "staticlib" OR
    NOT pnj_receipt_rustc_release STREQUAL "1.100.1" OR
    NOT pnj_receipt_cargo_release STREQUAL "1.100.1" OR
    NOT pnj_receipt_license_mit_sha256 STREQUAL pnj_mit_sha256 OR
    NOT pnj_receipt_license_apache_sha256 STREQUAL pnj_apache_sha256 OR
    NOT pnj_receipt_cpu_tuning STREQUAL "generic-arm64-runtime-simd" OR
    NOT pnj_features_type STREQUAL "ARRAY" OR NOT pnj_native_type STREQUAL "ARRAY" OR
    NOT pnj_features_length EQUAL 0 OR NOT pnj_native_length EQUAL 3 OR
    NOT pnj_receipt_source_dir STREQUAL pnj_source_real OR
    NOT pnj_receipt_library_path STREQUAL pnj_library_real OR
    NOT pnj_receipt_library_sha256 STREQUAL pnj_archive_sha256 OR
    NOT pnj_receipt_header_sha256 STREQUAL pnj_header_sha256 OR
    NOT pnj_receipt_cargo_lock_sha256 STREQUAL pnj_lock_sha256)
  message(FATAL_ERROR "PNJ2K build receipt does not match the pinned clean ARM64 Release source/archive")
endif()
set(pnj_native_set)
foreach(index RANGE 0 2)
  string(JSON pnj_native GET "${pnj_receipt}" native_static_libs ${index})
  if(NOT pnj_native MATCHES "^(-lSystem|-lc|-lm)$")
    message(FATAL_ERROR "PNJ2K native link requirements differ from the reviewed system-only dependencies")
  endif()
  list(APPEND pnj_native_set "${pnj_native}")
endforeach()
list(REMOVE_DUPLICATES pnj_native_set)
list(LENGTH pnj_native_set pnj_unique_native_length)
if(NOT pnj_unique_native_length EQUAL 3)
  message(FATAL_ERROR "PNJ2K native link requirements omit a reviewed system dependency")
endif()
file(READ "${AL_PNJ2K_LIBRARY}" pnj_magic OFFSET 0 LIMIT 8 HEX)
execute_process(COMMAND xcrun lipo -archs "${AL_PNJ2K_LIBRARY}"
  RESULT_VARIABLE pnj_arch_result OUTPUT_VARIABLE pnj_arches OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT pnj_magic STREQUAL "213c617263683e0a" OR NOT pnj_arch_result EQUAL 0 OR NOT pnj_arches STREQUAL "arm64")
  message(FATAL_ERROR "PNJ2K must be a static archive containing only native arm64 objects")
endif()
find_package(Threads REQUIRED)
add_library(ll::pnj2k STATIC IMPORTED GLOBAL)
set_target_properties(ll::pnj2k PROPERTIES IMPORTED_LOCATION "${AL_PNJ2K_LIBRARY}"
  INTERFACE_INCLUDE_DIRECTORIES "${AL_PNJ2K_SOURCE_DIR}/crates/pnj2k-capi/include"
  INTERFACE_LINK_LIBRARIES "Threads::Threads;c;m")
message(STATUS "Required JPEG2000 pixel decode: PNJ2K 0.3.0 ABI7 (${pnj_revision}); no automatic fallback")
