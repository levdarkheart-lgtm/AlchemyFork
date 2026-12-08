/**
 * @file altexturequalityresearch.h
 * @brief Temporary issue-68 research only; remove before shipping publication.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

class LLViewerTextureList;

namespace ALTextureQualityResearch
{
// Main-thread observation only. Default off; opt in with an existing private
// 0700 directory in ALCHEMY_TEXTURE_QUALITY_RESEARCH_DIRECTORY. No requests,
// texture references, settings or GPU callbacks are changed or retained.
void sample(const LLViewerTextureList& textures) noexcept;
// Explicit texture-list shutdown/destruction only: stop, drain, footer, join.
// Joining the writer is the sole permitted owner wait, outside the frame loop.
void shutdown() noexcept;
}
