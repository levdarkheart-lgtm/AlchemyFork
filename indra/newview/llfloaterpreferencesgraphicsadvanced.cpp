/**
 * @file llfloaterpreferencesgraphicsadvanced.cpp
 * @brief floater for adjusting camera position
 *
 * $LicenseInfo:firstyear=2021&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2021, Linden Research, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

#include "llviewerprecompiledheaders.h"
#include "llfloaterpreferencesgraphicsadvanced.h"

#include "alrendercapabilities.h"
#include "alrenderresourceinputs.h"
#include "llcheckboxctrl.h"
#include "llcombobox.h"
#include "llfeaturemanager.h"
#include "llfloaterpreference.h"
#include "llfloaterreg.h"
#include "llnotificationsutil.h"
#include "llrender.h"
#include "llsliderctrl.h"
#include "lltextbox.h"
#include "../almetal/almetalprobemips.h"
#include "lltrans.h"
#include "llviewercontrol.h"
#include "llviewertexturelist.h"
#include "llvoavatar.h"
#include "pipeline.h"
// [RLVa:KB] - Checked: 2010-03-18 (RLVa-1.2.0a)
#include "rlvactions.h"
// [/RLVa:KB]


LLFloaterPreferenceGraphicsAdvanced::LLFloaterPreferenceGraphicsAdvanced(const LLSD& key)
    : LLFloater(key)
{
    mCommitCallbackRegistrar.add("Pref.RenderOptionUpdate",            boost::bind(&LLFloaterPreferenceGraphicsAdvanced::onRenderOptionEnable, this));
    mCommitCallbackRegistrar.add("Pref.UpdateIndirectMaxNonImpostors", boost::bind(&LLFloaterPreferenceGraphicsAdvanced::updateMaxNonImpostors,this));
    mCommitCallbackRegistrar.add("Pref.UpdateIndirectMaxComplexity",   boost::bind(&LLFloaterPreferenceGraphicsAdvanced::updateMaxComplexity,this));

    mCommitCallbackRegistrar.add("Pref.Cancel", boost::bind(&LLFloaterPreferenceGraphicsAdvanced::onBtnCancel, this, _2));
    mCommitCallbackRegistrar.add("Pref.OK",     boost::bind(&LLFloaterPreferenceGraphicsAdvanced::onBtnOK, this, _2));

    mImpostorsChangedSignal = gSavedSettings.getControl("RenderAvatarMaxNonImpostors")->getSignal()->connect(boost::bind(&LLFloaterPreferenceGraphicsAdvanced::updateIndirectMaxNonImpostors, this, _2));
}

LLFloaterPreferenceGraphicsAdvanced::~LLFloaterPreferenceGraphicsAdvanced()
{
    mImpostorsChangedSignal.disconnect();
    mComplexityChangedSignal.disconnect();
    mComplexityModeChangedSignal.disconnect();
    mLODFactorChangedSignal.disconnect();
    mNumImpostorsChangedSignal.disconnect();
}

bool LLFloaterPreferenceGraphicsAdvanced::postBuild()
{
    mMainResolutionStatus = getChild<LLTextBox>("main resolution status");
    mFrameInterpolation = getChild<LLCheckBoxCtrl>("frame interpolation");
    mAntialiasing = getChild<LLComboBox>("fsaa");
    mAntialiasingQuality = getChild<LLComboBox>("fsaa quality");
    mSharpening = getChild<LLSliderCtrl>("RenderSharpness");
    mAuroraSharpening = getChild<LLSliderCtrl>("RenderAuroraSharpness");
    mMetalFXTemporalSharpening = getChild<LLSliderCtrl>("RenderMetalFXTemporalSharpness");
    refreshMainResolutionStatus();

    mComplexityChangedSignal = gSavedSettings.getControl("RenderAvatarMaxComplexity")->getCommitSignal()->connect(
        [this](LLControlVariable* control, const LLSD& new_val, const LLSD& old_val)
        {
            updateComplexityText();
        });
    mComplexityModeChangedSignal = gSavedSettings.getControl("RenderAvatarComplexityMode")->getSignal()->connect(
        [this](LLControlVariable* control, const LLSD& new_val, const LLSD& old_val)
        {
            updateComplexityMode(new_val);
        });
    mLODFactorChangedSignal = gSavedSettings.getControl("RenderVolumeLODFactor")->getCommitSignal()->connect(
        [this](LLControlVariable* control, const LLSD& new_val, const LLSD& old_val)
        {
            updateObjectMeshDetailText();
        });
    mNumImpostorsChangedSignal = gSavedSettings.getControl("RenderAvatarMaxNonImpostors")->getSignal()->connect(
        [this](LLControlVariable* control, const LLSD& new_val, const LLSD& old_val)
        {
            updateIndirectMaxNonImpostors(new_val);
        });
    return true;
}

void LLFloaterPreferenceGraphicsAdvanced::draw()
{
    refreshMainResolutionStatus();
    const auto& output = gPipeline.getMetalDisplayOutputStatus();
    std::string display_status = output.reason;
    if (output.edr)
        display_status += llformat("\nEffective HDR headroom: %.2fx; UI white unchanged", output.headroom);
    getChild<LLTextBox>("display output status")->setValue(display_status);

    namespace M = ALProbeMips;
    const auto phase = M::phase.load();
    const auto ready = M::stats.ready.load();
    const auto status = M::status();
    const char* message = "probe_copies_off";
    if (phase == M::Phase::paused)
    {
        if (status.seconds_remaining) message = "probe_copies_countdown";
        else switch (status.reason)
        {
            case M::Reason::system: message = "probe_copies_system"; break;
            case M::Reason::image: message = "probe_copies_image"; break;
            case M::Reason::device: message = "probe_copies_device"; break;
            default: message = "probe_copies_unknown"; break;
        }
    }
    else if (phase == M::Phase::recovering)
        message = ready && status.recently_used ? "probe_copies_restoring_active" : "probe_copies_restoring";
    else if (phase == M::Phase::active)
        message = !ready ? "probe_copies_waiting" :
            status.recently_used ? "probe_copies_active" : "probe_copies_ready";
    LLStringUtil::format_map_t args;
    args["[COUNT]"] = std::to_string(ready);
    args["[SECONDS]"] = std::to_string(status.seconds_remaining);
    getChild<LLTextBox>("probe copy status")->setValue(getString(message, args));

    LLFloater::draw();
}

void LLFloaterPreferenceGraphicsAdvanced::refreshMainResolutionStatus()
{
    // Rendering publishes the last successfully committed ordinary world view.
    // Reading this status must never prepare a scaler or alter saved settings.
    const auto& status = gPipeline.getMetalMainResolutionStatus();
    const auto controls = gPipeline.getMetalMainResolutionControls();
    const auto choice = ALRenderResourceInputs::mainResolutionModeFromSetting(
        gSavedSettings.getS32("RenderMetalMainResolutionMode"));
    const auto policy = ALRenderResourceInputs::mainResolutionPolicy(choice);
    const bool interpolation_available = gPipeline.isMetalFrameInterpolationAvailable();
    mFrameInterpolation->setEnabled(interpolation_available);
    // Keep the preference for supported modes, but show its actual inactive
    // state while a different mode or real-only fallback is selected.
    mFrameInterpolation->setValue(interpolation_available &&
        gSavedSettings.getBOOL("RenderMetalFrameInterpolation"));
    mFrameInterpolation->setToolTip(getString(interpolation_available
        ? "frame_interpolation_available" : "frame_interpolation_unavailable"));
    using Fallback = ALMainResolutionStatus::Fallback;
    const char* fallback_reason = "main_resolution_unavailable";
    switch (status.fallback)
    {
        case Fallback::Unavailable: break;
        case Fallback::SpatialAARequired: fallback_reason = "main_resolution_spatial_aa_required"; break;
        case Fallback::TemporalHDRRequired: fallback_reason = "main_resolution_temporal_hdr_required"; break;
        case Fallback::RestrictedVision: fallback_reason = "main_resolution_restricted_vision"; break;
        case Fallback::Wireframe: fallback_reason = "main_resolution_wireframe"; break;
        case Fallback::LegacyOrNoPost: fallback_reason = "main_resolution_legacy_or_no_post"; break;
    }
    const U32 aa = gSavedSettings.getU32("RenderFSAAType");
    const bool post_aa_selected = aa == 1 || aa == 2;
    const bool spatial_requires_aa = policy.usesSpatial() && !post_aa_selected;
    static LLCachedControl<bool> is_not_vintage(gSavedSettings, "RenderDisableVintageMode");
    const bool post_aa_available = controls.allowsPostAA();
    const bool cas_available = controls.allowsCAS();
    mAntialiasing->setEnabled(post_aa_available);
    mAntialiasingQuality->setEnabled(post_aa_available && post_aa_selected);
    mSharpening->setEnabled(is_not_vintage && cas_available);
    mAuroraSharpening->setEnabled(controls.allowsAuroraSharpening());
    mAuroraSharpening->setToolTip(getString(controls.allowsAuroraSharpening()
        ? "main_resolution_aurora_sharpening"
        : !controls.effective ? "main_resolution_pending"
        : policy.usesAurora() ? "main_resolution_aurora_sharpening_fallback"
        : "main_resolution_aurora_sharpening_select"));
    mMetalFXTemporalSharpening->setEnabled(controls.allowsMetalFXTemporalSharpening());
    LLStringUtil::format_map_t sharpening_args;
    sharpening_args["[REASON]"] = getString(fallback_reason);
    mMetalFXTemporalSharpening->setToolTip(getString(controls.allowsMetalFXTemporalSharpening()
        ? "main_resolution_metalfx_temporal_sharpening"
        : !controls.effective ? "main_resolution_pending"
        : policy.method == ALMainResolutionControls::Method::Temporal ? "main_resolution_metalfx_temporal_sharpening_fallback"
        : "main_resolution_metalfx_temporal_sharpening_select", sharpening_args));

    const std::string aa_tooltip = !post_aa_available ? getString("main_resolution_temporal_aa") :
        spatial_requires_aa ? getString("main_resolution_spatial_aa_required") : std::string{};
    const std::string cas_tooltip = !cas_available
        ? LLTrans::getString(post_aa_available ? "ReconstructionCASSpatial" : "ReconstructionCASTemporal")
        : !is_not_vintage ? getString("main_resolution_vintage_cas") : std::string{};
    mAntialiasing->setToolTip(aa_tooltip);
    mAntialiasingQuality->setToolTip(!aa_tooltip.empty() || post_aa_selected
        ? aa_tooltip : getString("main_resolution_aa_quality_disabled"));
    mSharpening->setToolTip(cas_tooltip);

    std::string text;
    std::string tooltip;
    if (!controls.effective)
    {
        text = getString("main_resolution_pending");
    }
    else
    {
        LLStringUtil::format_map_t args;
        args["[SCALE]"] = std::to_string(policy.percentage());
        using Method = ALMainResolutionControls::Method;
        switch (*controls.effective)
        {
            case Method::Native: args["[MODE]"] = getString("main_resolution_standard"); break;
            case Method::Linear: args["[MODE]"] = getString("main_resolution_linear", args); break;
            case Method::MetalFX: args["[MODE]"] = getString("main_resolution_metalfx", args); break;
            case Method::Temporal: args["[MODE]"] = getString("main_resolution_temporal", args); break;
            case Method::Aurora: args["[MODE]"] = getString("main_resolution_aurora", args); break;
        }
        if (*controls.effective != policy.method)
        {
            args["[REASON]"] = getString(fallback_reason);
            text = getString("main_resolution_fallback", args);
        }
        else
        {
            text = getString("main_resolution_active", args);
        }
        if (*controls.effective == Method::Aurora)
            text += "\n" + getString("main_resolution_aurora_controls");
        else if (!post_aa_available)
            text += "\n" + getString("main_resolution_temporal_controls");
        else if (!cas_available)
            text += "\n" + cas_tooltip;
        if (status.scene_width && status.scene_height && status.output_width && status.output_height)
        {
            args["[SCENE]"] = std::to_string(status.scene_width) + "×" + std::to_string(status.scene_height);
            args["[OUTPUT]"] = std::to_string(status.output_width) + "×" + std::to_string(status.output_height);
            text += "\n" + getString("main_resolution_dimensions", args);
            args["[BIAS]"] = llformat("%.2f", status.material_mip_bias);
            tooltip = text + "\n" + getString("main_resolution_mip_adjustment", args);
        }
    }
    if (tooltip.empty()) tooltip = text;
    if (interpolation_available && gSavedSettings.getBOOL("RenderMetalFrameInterpolation"))
    {
        // Detailed state stays in the existing tooltip; retain normal FPS.
        tooltip += "\n" + gGL.getMetalFrameInterpolationStatusText();
    }
    if (text != mMainResolutionStatus->getText())
    {
        mMainResolutionStatus->setText(text);
    }
    if (tooltip != mMainResolutionStatus->getToolTip())
        mMainResolutionStatus->setToolTip(tooltip);
}

void LLFloaterPreferenceGraphicsAdvanced::onOpen(const LLSD& key)
{
    refresh();
}

void LLFloaterPreferenceGraphicsAdvanced::onClickCloseBtn(bool app_quitting)
{
    LLFloaterPreference* instance = LLFloaterReg::findTypedInstance<LLFloaterPreference>("preferences");
    if (instance)
    {
        instance->cancel({"RenderQualityPerformance"});
    }
    updateMaxComplexity();
}

void LLFloaterPreferenceGraphicsAdvanced::onRenderOptionEnable()
{
    LLFloaterPreference* instance = LLFloaterReg::findTypedInstance<LLFloaterPreference>("preferences");
    if (instance)
    {
        instance->refresh();
    }

    refreshEnabledGraphics();
}

void LLFloaterPreferenceGraphicsAdvanced::refresh()
{
    refreshMainResolutionStatus();

    LLSliderCtrl* draw_distance = getChild<LLSliderCtrl>("DrawDistance");
    cap_draw_distance_control(draw_distance, draw_distance);

    // sliders and their text boxes
    //  mPostProcess = gSavedSettings.getS32("RenderGlowResolutionPow");
    // slider text boxes
    updateSliderText(getChild<LLSliderCtrl>("ObjectMeshDetail",     true), getChild<LLTextBox>("ObjectMeshDetailText",      true));
    updateSliderText(getChild<LLSliderCtrl>("FlexibleMeshDetail",   true), getChild<LLTextBox>("FlexibleMeshDetailText",    true));
    updateSliderText(getChild<LLSliderCtrl>("TreeMeshDetail",       true), getChild<LLTextBox>("TreeMeshDetailText",        true));
    updateSliderText(getChild<LLSliderCtrl>("AvatarMeshDetail",     true), getChild<LLTextBox>("AvatarMeshDetailText",      true));
    updateSliderText(getChild<LLSliderCtrl>("AvatarPhysicsDetail",  true), getChild<LLTextBox>("AvatarPhysicsDetailText",       true));
    updateSliderText(getChild<LLSliderCtrl>("TerrainMeshDetail",    true), getChild<LLTextBox>("TerrainMeshDetailText",     true));
    updateSliderText(getChild<LLSliderCtrl>("RenderPostProcess",    true), getChild<LLTextBox>("PostProcessText",           true));
    updateSliderText(getChild<LLSliderCtrl>("GlowResolution",        true), getChild<LLTextBox>("GlowResolutionText",         true));
    LLAvatarComplexityControls::setIndirectControls();
    setMaxNonImpostorsText(
        gSavedSettings.getU32("RenderAvatarMaxNonImpostors"),
        getChild<LLTextBox>("IndirectMaxNonImpostorsText", true));
    LLAvatarComplexityControls::setText(
        gSavedSettings.getU32("RenderAvatarMaxComplexity"),
        getChild<LLTextBox>("IndirectMaxComplexityText", true));
    refreshEnabledState();

    bool enable_complexity = gSavedSettings.getS32("RenderAvatarComplexityMode") != LLVOAvatar::AV_RENDER_ONLY_SHOW_FRIENDS;
    getChild<LLSliderCtrl>("IndirectMaxComplexity")->setEnabled(enable_complexity);
    getChild<LLSliderCtrl>("IndirectMaxNonImpostors")->setEnabled(enable_complexity);
}

void LLFloaterPreferenceGraphicsAdvanced::refreshEnabledGraphics()
{
    refreshMainResolutionStatus();
    refreshEnabledState();
}

void LLFloaterPreferenceGraphicsAdvanced::updateMaxComplexity()
{
    // Called when the IndirectMaxComplexity control changes
    LLAvatarComplexityControls::updateMax(
        getChild<LLSliderCtrl>("IndirectMaxComplexity"),
        getChild<LLTextBox>("IndirectMaxComplexityText"));
}

void LLFloaterPreferenceGraphicsAdvanced::updateComplexityMode(const LLSD& newvalue)
{
    bool enable_complexity = newvalue.asInteger() != LLVOAvatar::AV_RENDER_ONLY_SHOW_FRIENDS;
    getChild<LLSliderCtrl>("IndirectMaxComplexity")->setEnabled(enable_complexity);
    getChild<LLSliderCtrl>("IndirectMaxNonImpostors")->setEnabled(enable_complexity);
}

void LLFloaterPreferenceGraphicsAdvanced::updateComplexityText()
{
    LLAvatarComplexityControls::setText(gSavedSettings.getU32("RenderAvatarMaxComplexity"),
        getChild<LLTextBox>("IndirectMaxComplexityText", true));
}

void LLFloaterPreferenceGraphicsAdvanced::updateObjectMeshDetailText()
{
    updateSliderText(getChild<LLSliderCtrl>("ObjectMeshDetail", true), getChild<LLTextBox>("ObjectMeshDetailText", true));
}

void LLFloaterPreferenceGraphicsAdvanced::updateSliderText(LLSliderCtrl* ctrl, LLTextBox* text_box)
{
    if (text_box == NULL || ctrl== NULL)
        return;

    // get range and points when text should change
    F32 value = (F32)ctrl->getValue().asReal();
    F32 min = ctrl->getMinValue();
    F32 max = ctrl->getMaxValue();
    F32 range = max - min;
    llassert(range > 0);
    F32 midPoint = min + range / 3.0f;
    F32 highPoint = min + (2.0f * range / 3.0f);

    // choose the right text
    if (value < midPoint)
    {
        text_box->setText(LLTrans::getString("GraphicsQualityLow"));
    }
    else if (value < highPoint)
    {
        text_box->setText(LLTrans::getString("GraphicsQualityMid"));
    }
    else
    {
        text_box->setText(LLTrans::getString("GraphicsQualityHigh"));
    }
}

void LLFloaterPreferenceGraphicsAdvanced::updateMaxNonImpostors()
{
    // Called when the IndirectMaxNonImpostors control changes
    // Responsible for fixing the slider label (IndirectMaxNonImpostorsText) and setting RenderAvatarMaxNonImpostors
    LLSliderCtrl* ctrl = getChild<LLSliderCtrl>("IndirectMaxNonImpostors",true);
    U32 value = ctrl->getValue().asInteger();

    if (0 == value || LLVOAvatar::NON_IMPOSTORS_MAX_SLIDER <= value)
    {
        value=0;
    }
    gSavedSettings.setU32("RenderAvatarMaxNonImpostors", value);
    LLVOAvatar::updateImpostorRendering(value); // make it effective immediately
    setMaxNonImpostorsText(value, getChild<LLTextBox>("IndirectMaxNonImpostorsText"));
}

void LLFloaterPreferenceGraphicsAdvanced::updateIndirectMaxNonImpostors(const LLSD& newvalue)
{
    U32 value = newvalue.asInteger();
    if ((value != 0) && (value != gSavedSettings.getU32("IndirectMaxNonImpostors")))
    {
        gSavedSettings.setU32("IndirectMaxNonImpostors", value);
    }
    setMaxNonImpostorsText(value, getChild<LLTextBox>("IndirectMaxNonImpostorsText"));
}

void LLFloaterPreferenceGraphicsAdvanced::setMaxNonImpostorsText(U32 value, LLTextBox* text_box)
{
    if (0 == value)
    {
        text_box->setText(LLTrans::getString("no_limit"));
    }
    else
    {
        text_box->setText(llformat("%d", value));
    }
}

void LLFloaterPreferenceGraphicsAdvanced::refreshEnabledState()
{
    // Native SSAO, depth of field and shadows are independent quality
    // features. None depends on an optional GL shader or VBO mode.
    const bool ssao_available = LLFeatureManager::instance().isFeatureAvailable("RenderDeferredSSAO");
    LLCheckBoxCtrl* ctrl_ssao = getChild<LLCheckBoxCtrl>("UseSSAO");
    ctrl_ssao->setEnabled(ssao_available);
    if (!ssao_available) ctrl_ssao->setValue(false);

    getChild<LLCheckBoxCtrl>("UseDoF")->setEnabled(true);

    const bool shadows_available = LLFeatureManager::instance().isFeatureAvailable("RenderShadowDetail");
    LLComboBox* ctrl_shadow = getChild<LLComboBox>("ShadowDetail");
    ctrl_shadow->setEnabled(shadows_available);
    getChild<LLTextBox>("RenderShadowDetailText")->setEnabled(shadows_available);
    if (!shadows_available) ctrl_shadow->setValue(0);

    static LLCachedControl<bool> is_not_vintage(gSavedSettings, "RenderDisableVintageMode");
    getChild<LLComboBox>("TonemapType")->setEnabled(is_not_vintage);
    getChild<LLTextBox>("TonemapTypeText")->setEnabled(is_not_vintage);
    getChild<LLSliderCtrl>("TonemapMix")->setEnabled(is_not_vintage);
    getChild<LLSliderCtrl>("RenderExposure")->setEnabled(is_not_vintage);

    LLComboBox* af_combo = getChild<LLComboBox>("anisotropic_filter");
    const F32 max_anisotropy = gRenderCapabilities.maxAnisotropy();
    af_combo->setEnabled(LLFeatureManager::instance().isFeatureAvailable("RenderAnisotropicLevel") &&
        gRenderCapabilities.hasAnisotropicFiltering() && max_anisotropy >= 2.f);
    if (2.f > max_anisotropy) af_combo->remove("2x");
    if (4.f > max_anisotropy) af_combo->remove("4x");
    if (8.f > max_anisotropy) af_combo->remove("8x");
    if (16.f > max_anisotropy) af_combo->remove("16x");
}

void LLFloaterPreferenceGraphicsAdvanced::onBtnOK(const LLSD& userdata)
{
    LLFloaterPreference* instance = LLFloaterReg::getTypedInstance<LLFloaterPreference>("preferences");
    if (instance)
    {
        instance->onBtnOK(userdata);
    }
}

void LLFloaterPreferenceGraphicsAdvanced::onBtnCancel(const LLSD& userdata)
{
    LLFloaterPreference* instance = LLFloaterReg::getTypedInstance<LLFloaterPreference>("preferences");
    if (instance)
    {
        instance->onBtnCancel(userdata);
    }
}
