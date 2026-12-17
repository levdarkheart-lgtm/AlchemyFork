/**
 * @file llvoavatar_attachment_visibility.inl
 * @brief Call-local attachment visibility, shared with the CPU contract fixture.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
bool LLVOAvatar::shouldCullAttachment(bool impostor_render)
{
    // Control avatars can delegate isImpostor() to an attached avatar. RLVa's
    // complexity query uses a real clock and can request an impostor update.
    // Preserve the original queries and their order for those owners/passes.
    if (mIsControlAvatar || impostor_render ||
        RlvActions::hasBehaviour(RLV_BHVR_SETCAM_AVDIST))
    {
        return ((!impostor_render && isImpostor())
                || isInMuteList()
                || (AOA_JELLYDOLL == getOverallAppearance() && !needsImpostorUpdate()));
    }

    // Outside those cases, isImpostor and getOverallAppearance repeat the
    // same mute/complexity/cost queries. Resolve each only once for this call;
    // policy and publication can change before another attachment or view.
    const bool rank_impostor = sLimitNonImpostors && (mUpdatePeriod > 1);
    if (isSelf() || mVisuallyMuteSetting == AV_ALWAYS_RENDER)
    {
        return rank_impostor || isInMuteList();
    }
    if (mVisuallyMuteSetting == AV_DO_NOT_RENDER)
    {
#ifdef JELLYDOLLS_SHOULD_IMPOSTOR
        return true;
#else
        return rank_impostor || isInMuteList() || !needsImpostorUpdate();
#endif
    }
    return isInMuteList() || isTooComplex() || isTooSlow() || rank_impostor;
}
