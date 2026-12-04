# Test-only extraction of the viewer's actual sky handoff. No shipping helper.
if(NOT DEFINED PIPELINE_SOURCE OR NOT DEFINED OUTPUT_DIR)
  message(FATAL_ERROR "Sky handoff extraction requires PIPELINE_SOURCE and OUTPUT_DIR")
endif()
file(READ "${PIPELINE_SOURCE}" pipeline)

function(extract_sky_block begin end name)
  string(FIND "${pipeline}" "${begin}" first)
  string(FIND "${pipeline}" "${begin}" last REVERSE)
  string(FIND "${pipeline}" "${end}" finish)
  string(FIND "${pipeline}" "${end}" last_finish REVERSE)
  if(first LESS 0 OR NOT first EQUAL last OR finish LESS first OR
     NOT finish EQUAL last_finish)
    message(FATAL_ERROR "Viewer sky handoff anchors changed or are not unique: ${name}")
  endif()
  math(EXPR length "${finish} - ${first}")
  string(SUBSTRING "${pipeline}" ${first} ${length} body)
  file(WRITE "${OUTPUT_DIR}/${name}.inl" "${body}\n")
  string(SHA256 body_sha "${body}")
  set("${name}_sha" "${body_sha}" PARENT_SCOPE)
endfunction()

file(MAKE_DIRECTORY "${OUTPUT_DIR}")
extract_sky_block(
  "\n            ready->has_sky = capture.modern_sky_valid && capture.modern_sky_drawn;"
  "\n            capture.main_lighting_ready = std::move(ready);"
  main_lighting_sky_stage)
# Include the serial producer too: a fixture-only assignment could mask a stale
# original owner, or drift from the attachment selection used by the viewer.
extract_sky_block(
  "\n        capture.modern_sky.scene.stars_texture = capture.target->colorTexture("
  "\n        if (!capture.renderer->compositeModernSky(*target,"
  serial_lighting_sky_binding)
file(SHA256 "${PIPELINE_SOURCE}" pipeline_sha)
file(WRITE "${OUTPUT_DIR}/sky_handoff_source.txt"
  "pipeline_sha256=${pipeline_sha}\nmain_stage_sha256=${main_lighting_sky_stage_sha}\nserial_binding_sha256=${serial_lighting_sky_binding_sha}\n")
