#!/usr/bin/env python3
"""Packaged graphics quality, native GPU classification and callback lifetimes."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
OBSOLETE = {
    "RenderVBOEnable", "RenderVBOMappingDisable", "RenderUseStreamVBO",
    "RenderDownScaleMethod", "RenderGLMultiThreadedTextures", "RenderGLContextCoreProfile",
    "RenderMaxOpenGLVersion", "RenderGLContext10bitSDR", "RenderNsightDebugSupport",
    "RenderUseVAO", "RenderPreferStreamDraw", "RenderDeferred", "RenderTerrainDetail",
    "GPUBenchmarkResult", "SkipBenchmark", "RenderClass1MemoryBandwidth", "RenderCPUBasis",
    "ALMesaRDNA35SettingsRestored", "RenderMetalCompactInputs", "RenderMetalJoinStaticDraws",
    "RenderMetalHalfResolutionSSAO",
    "RenderMetalSSAOResolution", "RenderMetalCoarseExposureMeter",
    "RenderMetalBatchUnshadowedProjectors",
    "RenderMetalAnimatedAlphaStabilization", "RenderMetalAnimatedAlphaParallaxHistory",
    "RenderMetalAnimatedAlphaReactivity",
    "RenderMetalSSRStratifiedFourRays",
}


def block(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise ValueError("unclosed production body")


def llsd_map(element):
    entries = list(element)
    assert len(entries) % 2 == 0, "malformed LLSD map"
    result = {}
    for key, value in zip(entries[::2], entries[1::2]):
        assert key.tag == "key" and key.text not in result, "duplicate or invalid key"
        result[key.text] = value
    return result


def statement(source, beginning):
    start = source.index(beginning)
    depth = 0
    for index in range(start, len(source)):
        depth += (source[index] == "{") - (source[index] == "}")
        if source[index] == ";" and depth == 0:
            return source[start:index + 1]
    raise ValueError("unclosed production statement")


def verify_packaging(read, advanced):
    settings = {}
    for name in ("settings.xml", "settings_alchemy.xml"):
        settings.update(llsd_map(ET.fromstring(read("indra/newview/app_settings/" + name)).find("map")))
    assert not OBSOLETE.intersection(settings), "retired settings still exposed"
    initialization = block(read("indra/newview/llappviewer.cpp"), "bool LLAppViewer::initConfiguration()")
    retirement = statement(initialization, "for (const char* name : {")
    assert re.search(r"\}\)\s*gSavedSettings\.retireControl\(name\);$", retirement), "startup retirement loop is not applied"
    tombstones = set(re.findall(r'"([A-Za-z0-9_]+)"', retirement))
    assert OBSOLETE <= tombstones, "obsolete backend settings can return through existing profiles"
    retained_native = {"RenderMetalMainLightingRenderPass", "RenderMetalSmallLightingTiles",
                       "RenderMetalShadowViewOverlap", "RenderMetalGroupSources",
                       "RenderMetalGroupSourceStability", "RenderMetalAnimatedSources"}
    assert retained_native <= settings.keys(), "selected native controls were removed"
    assert not retained_native.intersection(tombstones), "selected native controls were retired"
    main_lighting = llsd_map(settings["RenderMetalMainLightingRenderPass"])
    assert main_lighting["Type"].text == "Boolean" and main_lighting["Value"].text == "1", "selected main lighting must stay enabled by default"
    # These are engine defaults, independent of graphics quality or resolution.
    # Keep internal reference overrides without exposing experiment menu items.
    promoted = {"RenderMetalProbeDirectWalk", "RenderMetalShadowViewOverlap",
                "RenderMetalShadowLateJoin", "RenderMetalLampDepthReject",
                "RenderMetalUnshadowedProjector"}
    pipeline = read("indra/newview/pipeline.cpp")
    for name in promoted:
        value = llsd_map(settings[name])
        assert value["Type"].text == "Boolean" and value["Value"].text == "1", f"{name}: production default disabled"
        assert value["Persist"].text == "0", f"{name}: reference override must not persist"
        fallbacks = re.findall(r'gSavedSettings,\s*"' + name + r'",\s*(true|false)\)', pipeline)
        assert fallbacks and set(fallbacks) == {"true"}, f"{name}: native default disagrees with settings"
    menu = ET.fromstring(read("indra/newview/skins/default/xui/en/menu_viewer.xml"))
    assert not promoted.intersection(node.get("parameter") for node in menu.iter()), "promoted experiment remains in menu"
    assert not OBSOLETE.intersection(node.get("parameter") for node in menu.iter()), "retired experiment remains in menu"
    # Sampling is an engine policy in all graphics/reconstruction profiles.
    # Keep the existing view certificate rather than resurrecting an OFF override.
    ssr = block(pipeline, "bool LLPipeline::fillMetalImpostorScreenSpaceReflections()")
    assert "gSavedSettings" not in ssr and "LLCachedControl" not in ssr, "SSR sampling still depends on a setting"
    certificate = statement(ssr, "constants.config[2] =")
    assert re.fullmatch(r"constants\.config\[2\]\s*=\s*isMainWorldPass\(\)\s*&&\s*"
                        r"mRT\s*==\s*&mMainRT\s*&&\s*!gSnapshot\s*&&\s*!gCubeSnapshot\s*&&\s*"
                        r"!sCutoutRender\s*&&\s*!sRenderingHUDs\s*&&\s*"
                        r"!capture\.hero_probe_face_capture\s*&&\s*!capture\.reflection_probe_face_capture\s*;",
                        certificate), "automatic four-ray sampling lost its main-view certificate"
    interpolation = llsd_map(settings["RenderMetalFrameInterpolation"])
    assert interpolation["Value"].text == "0", "interpolation default must stay off"
    assert not any(node.get("parameter") == "RenderMetalFrameInterpolation" for node in menu.iter()), "interpolation still exposed in Rendering"
    checkbox = advanced.find(".//check_box[@control_name='RenderMetalFrameInterpolation']")
    assert checkbox is not None, "interpolation checkbox missing from Advanced Graphics"
    assert checkbox.get("enabled") == "false" and "(Experimental)" in checkbox.get("label", ""), "interpolation must start disabled and be labelled experimental"
    feature_table = read("indra/newview/featuretable_mac.txt")
    assert not any(re.search(r"^\s*" + name + r"\s", feature_table, re.M) for name in promoted), "quality profile overrides production optimization"
    commands = llsd_map(ET.fromstring(read("indra/newview/app_settings/cmd_line.xml")).find("map"))
    assert "gpubenchmark" not in commands, "retired automatic benchmark command still advertised"
    # GL-named settings with real native consumers must not be removed by a name sweep.
    assert {"RenderMaxVBOSize", "RenderGLMultiThreadedMedia", "RenderMetalMultiThreadedTextures",
            "RenderDepthOfField", "RenderDeferredSSAO", "AlchemyRenderWaterWaves"} <= settings.keys()
    for filename in ("panel_preferences_graphics1.xml", "floater_preferences_graphics_advanced.xml",
                     "panel_performance_preferences.xml", "panel_lightbox_scene.xml"):
        ui = ET.fromstring(read("indra/newview/skins/default/xui/en/" + filename))
        for node in ui.iter():
            name = node.get("control_name")
            assert not name or name in settings, f"{filename}: unknown setting {name}"
            assert node.get("name") not in {"advanced_lighting_model", "UseLightShaders"}
    controls = {node.get("name"): node for node in advanced.iter() if node.get("name")}
    for name in ("UseSSAO", "UseDoF", "ShadowDetail", "fsaa", "fsaa quality", "anisotropic_filter",
                 "ReflectionDetail", "ReflectionLevel", "ProbeCount", "Mirrors", "MirrorResolution"):
        assert name in controls, f"native quality control lost: {name}"
    assert {node.get("value") for node in controls["fsaa"]} == {"0", "1", "2"}, "native AA choices lost"
    assert "SSAOResolution" not in controls, "retired SSAO quality selector still exposed"
    aurora = controls["RenderAuroraSharpness"]
    assert aurora.tag == "slider" and aurora.get("control_name") == "RenderAuroraSharpness"
    assert {key: aurora.get(key) for key in ("min_val", "max_val", "increment", "decimal_digits", "initial_value")} == {
        "min_val": "0", "max_val": "100", "increment": "1", "decimal_digits": "0", "initial_value": "80"}
    assert "%" in aurora.get("label", "") and aurora.get("show_text") == "true"
    sharpness = llsd_map(settings["RenderAuroraSharpness"])
    assert sharpness["Type"].text == "S32" and sharpness["Value"].text == "80" and sharpness["Persist"].text == "1"
    temporal = controls["RenderMetalFXTemporalSharpness"]
    assert temporal.tag == "slider" and temporal.get("control_name") == "RenderMetalFXTemporalSharpness"
    assert {key: temporal.get(key) for key in ("min_val", "max_val", "increment", "decimal_digits", "initial_value")} == {
        "min_val": "0", "max_val": "100", "increment": "1", "decimal_digits": "0", "initial_value": "0"}
    assert temporal.get("label") == "MetalFX Temporal sharpening (%):" and temporal.get("show_text") == "true"
    assert int(temporal.get("left")) + int(temporal.get("width")) <= int(advanced.get("width")) - 20
    assert int(temporal.get("label_width")) >= 220, "Temporal sharpening label needs room beside its slider"
    sharpness = llsd_map(settings["RenderMetalFXTemporalSharpness"])
    assert sharpness["Type"].text == "S32" and sharpness["Value"].text == "0" and sharpness["Persist"].text == "1"
    children = list(advanced)
    assert children[children.index(aurora) + 1] is temporal and int(temporal.get("top_delta")) >= 22
    # The extra row must leave the established footer and column spacing intact.
    assert int(advanced.get("height")) - int(controls["horiz_border"].get("top")) == 37
    assert int(controls["vert_border"].get("height")) == int(controls["horiz_border"].get("top")) - 38
    assert "sharpening off" not in controls["main resolution mode"].get("tool_tip", "").lower()
    if "main resolution status" in controls:
        status = controls["main resolution status"]
        children = list(advanced)
        selector_index = children.index(controls["main resolution mode"])
        assert children[selector_index + 1] is status, "effective mode status must stay beside the selector"
        assert not status.get("control_name"), "rendered status must not edit a saved setting"
        assert status.get("wrap") == "true" and int(status.get("height")) >= 32, "fallback reason needs two lines"
        assert int(status.get("left")) + int(status.get("width")) < int(controls["vert_border"].get("left")), "status overlaps the other column"
        if "MainResolutionMetalFX75" in controls:
            expected_modes = {
                "MainResolutionStandard": "0", "MainResolutionHalf": "1", "MainResolutionMetalFX": "2",
                "MainResolutionMetalFX67": "3", "MainResolutionMetalFX75": "4"}
            if "MainResolutionTemporal50" in controls:
                expected_modes.update(MainResolutionTemporal50="5", MainResolutionTemporal67="6", MainResolutionTemporal75="7")
            if "MainResolutionAurora67" in controls:
                expected_modes.update(MainResolutionAurora67="8")
            assert {node.get("name"): node.get("value") for node in controls["main resolution mode"]} == expected_modes, "saved resolution choice IDs changed"
            mode = llsd_map(settings["RenderMetalMainResolutionMode"])
            assert mode["Type"].text == "S32" and mode["Persist"].text == "1" and mode["Value"].text == "0", "Standard must stay the persistent default"
            assert int(status.get("height")) >= 48, "effective scale and dimensions need room beside a fallback reason"
    for language in ROOT.joinpath("indra/newview/skins/default/xui").iterdir():
        name = f"indra/newview/skins/default/xui/{language.name}/floater_preferences_graphics_advanced.xml"
        if not ROOT.joinpath(name).is_file():
            continue
        translated = ET.fromstring(read(name))
        for node in translated.iter():
            assert node.get("name") not in {"vbo", "UseLightShaders", "antialiasing restart"}
            assert "OpenGL" not in node.get("tool_tip", ""), f"obsolete tooltip in {language.name}"
    waves = llsd_map(settings["AlchemyRenderWaterWaves"])
    assert "OpenGL" not in waves["Comment"].text and waves["Value"].text == "1"
    for filename in ("featuretable.txt", "featuretable_mac.txt", "featuretable_linux.txt"):
        for line in read("indra/newview/" + filename).splitlines():
            fields = line.split()
            assert not fields or fields[0] not in OBSOLETE, f"dead feature in {filename}"
    presets = block(read("indra/newview/llpresetsmanager.cpp"), "void LLPresetsManager::getGraphicsControlNames(")
    names = set(re.findall(r'"([A-Za-z0-9_]+)"', presets))
    assert names <= settings.keys(), "preset refers to a removed setting"
    assert {"RenderFSAAType", "RenderFSAASamples", "RenderDepthOfField", "RenderDeferredSSAO",
            "RenderShadowDetail", "RenderMirrors", "RenderReflectionProbeCount", "RenderAuroraSharpness",
            "RenderMetalFXTemporalSharpness"} <= names
    print("native graphics packaging: settings, startup tombstones, retained controls, bindings, translations, feature tables and presets passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision")
    parser.add_argument("--runtime-only", action="store_true")
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--emit-source", type=Path)
    parser.add_argument("--include-dir", type=Path, action="append", default=[])
    args = parser.parse_args()

    def read(name):
        if args.revision:
            return subprocess.check_output(["git", "show", f"{args.revision}:{name}"], cwd=ROOT, text=True)
        return ROOT.joinpath(name).read_text()

    source = read("indra/newview/llfloaterpreferencesgraphicsadvanced.cpp")
    advanced = ET.fromstring(read("indra/newview/skins/default/xui/en/floater_preferences_graphics_advanced.xml"))
    if not args.runtime_only:
        verify_packaging(read, advanced)
    methods = block(source, "void LLFloaterPreferenceGraphicsAdvanced::refreshEnabledState()")
    methods += "\n" + block(source, "LLFloaterPreferenceGraphicsAdvanced::~LLFloaterPreferenceGraphicsAdvanced()")
    has_resolution_status = "void LLFloaterPreferenceGraphicsAdvanced::refreshMainResolutionStatus()" in source
    has_reconstruction_controls = "getMetalMainResolutionControls()" in source
    if has_reconstruction_controls and not args.runtime_only:
        lens = ET.fromstring(read("indra/newview/skins/default/xui/en/panel_lightbox_lens.xml"))
        assert lens.find(".//setting_row[@name='sharp_cas']").get("control_name") == "RenderCASSharpness"
        assert not lens.find(".//text[@name='sharp_cas_status']").get("control_name")
    if has_resolution_status:
        methods += "\n" + block(source, "void LLFloaterPreferenceGraphicsAdvanced::refreshMainResolutionStatus()")
        methods += "\n" + block(source, "void LLFloaterPreferenceGraphicsAdvanced::draw()")
    if "void LLFloaterPreferenceGraphicsAdvanced::disableUnavailableSettings()" in source:
        methods += "\n" + block(source, "void LLFloaterPreferenceGraphicsAdvanced::disableUnavailableSettings()")
    feature = read("indra/newview/llfeaturemanager.cpp")
    feature_header = read("indra/newview/llfeaturemanager.h")
    methods += "\n" + block(feature, "bool LLFeatureManager::loadGPUClass()")
    performance = read("indra/newview/llfloaterperformance.cpp")
    if "bool is_ALM_available()" in performance:
        methods += "\n" + block(performance, "bool is_ALM_available()")
    methods += "\n" + block(performance, "void LLFloaterPerformance::onClickShadows()")
    names = sorted({node.get("name") for node in advanced.iter() if node.get("name")})
    literals = ",\n".join("{" + json.dumps(name) + ", {}}" for name in names)
    generated = (HERE.joinpath("native_graphics_preferences_fixture.cpp").read_text()
                 .replace("// @PACKAGED_NAMES@", literals).replace("// @PRODUCTION_METHODS@", methods))
    if has_reconstruction_controls:
        status_header = read("indra/newview/almainresolutionstatus.h")
        generated = generated.replace("// @RESOLUTION_CONTROL_TYPES@", "\n\n".join(
            statement(status_header, "struct " + name)
            for name in ("ALMainResolutionControls", "ALMainResolutionStatus")))
        shared_strings = {node.get("name"): (node.text or "").strip() for node in
                          ET.fromstring(read("indra/newview/skins/default/xui/en/strings.xml")).findall("string")
                          if node.get("name", "").startswith("Reconstruction")}
        generated = generated.replace("// @SHARED_RECONSTRUCTION_STRINGS@", ",\n".join(
            "{" + json.dumps(key) + ", " + json.dumps(value) + "}" for key, value in shared_strings.items()))
    strings = {node.get("name"): (node.text or "").strip() for node in advanced.findall("string")}
    generated = generated.replace("// @STATUS_STRINGS@", ",\n".join(
        "{" + json.dumps(key) + ", " + json.dumps(value) + "}" for key, value in strings.items()))
    generated = generated.replace("// @RESOLUTION_STATUS_TESTS@", "checkResolutionStatus();" if has_resolution_status else "")
    generated = "#define HAS_RESOLUTION_STATUS " + str(int(has_resolution_status)) + "\n" + generated
    generated = "#define HAS_AURORA_SHARPNESS " + str(int(advanced.find(".//slider[@control_name='RenderAuroraSharpness']") is not None)) + "\n" + generated
    generated = "#define HAS_METALFX_TEMPORAL_SHARPNESS " + str(int(advanced.find(".//slider[@control_name='RenderMetalFXTemporalSharpness']") is not None)) + "\n" + generated
    generated = "#define HAS_RECONSTRUCTION_CONTROLS " + str(int(has_reconstruction_controls)) + "\n" + generated
    generated = "#define HAS_AURORA_RESOLUTION " + str(int("main_resolution_aurora" in strings)) + "\n" + generated
    generated = "#define HAS_TEMPORAL_RESOLUTION " + str(int("main_resolution_temporal" in strings)) + "\n" + generated
    generated = "#define HAS_SCALED_RESOLUTION " + str(int("ALRenderResourceInputs::mainResolutionPolicy(choice)" in source)) + "\n" + generated
    hookups = "\n".join(statement(source, name + " =") for name in
                         ("mImpostorsChangedSignal", "mNumImpostorsChangedSignal"))
    generated = generated.replace("// @PRODUCTION_HOOKUPS@", hookups)
    generated = generated.replace("// @GPU_CLASS_ENUM@", statement(feature_header, "typedef enum EGPUClass"))
    accessors = "\n".join(block(feature_header, signature) for signature in
                          ("EGPUClass getGPUClass()", "std::string& getGPUString()", "F32 getGPUMemoryBandwidth()"))
    generated = generated.replace("// @FEATURE_ACCESSORS@", accessors)
    if args.emit_source:
        args.emit_source.parent.mkdir(parents=True, exist_ok=True)
        args.emit_source.write_text(generated)
        return 0

    def run(directory):
        directory.mkdir(parents=True, exist_ok=True)
        cpp, binary = directory / "preferences.cpp", directory / "preferences"
        cpp.write_text(generated)
        receipt = {"revision": args.revision or "working-tree",
                   "source_sha256": hashlib.sha256(generated.encode()).hexdigest(), "runs": []}
        code = 0
        includes = [flag for path in args.include_dir for flag in ("-isystem", str(path))]
        includes += ["-I", str(ROOT / "indra/alrender"), "-I", str(ROOT / "indra/llcommon")]
        for name, argv in [("compile", ["clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                                        "-Wno-unused-parameter", *includes,
                                        "-fsanitize=address,undefined",
                                        "-fno-sanitize-recover=undefined", "-fno-omit-frame-pointer",
                                        str(cpp), "-o", str(binary)]), ("run", [str(binary)])]:
            result = subprocess.run(argv, capture_output=True, text=True)
            directory.joinpath(name + ".stdout").write_text(result.stdout)
            directory.joinpath(name + ".stderr").write_text(result.stderr)
            receipt["runs"].append({"name": name, "argv": argv, "exit": result.returncode})
            print(result.stdout, end="")
            print(result.stderr, end="")
            code = result.returncode
            if code:
                break
        directory.joinpath("receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
        return code

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix="alchemy-native-preferences-") as directory:
        return run(Path(directory))


if __name__ == "__main__":
    raise SystemExit(main())
