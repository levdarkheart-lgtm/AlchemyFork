// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include "almetalresourceplan.h"
#include <cstdio>
class ALMetalDevice;
namespace ALTextureTrial
{
using Face = ALMetalResourcePlanning::ProbeFace;
inline thread_local Face ordinary;
struct Capture
{
    Face prior = ordinary;
    explicit Capture(Face face) { ordinary = face; }
    ~Capture() { ordinary = prior; }
};
enum class Stage : unsigned { off, learning, selecting, retained, preparing, resident, draining, releasing, failed };
struct Status
{
    Stage stage = Stage::off;
    unsigned failure = 0, epoch = 0, readers = 0;
    std::uint64_t retained = 0, bytes = 0, requests = 0, attached = 0;
};
// Main-owner transitions. Metal setup, selection and destruction run on a
// separate serial queue. Commands only consume an immutable published set.
bool start(const ALMetalDevice&, std::FILE* candidates, std::FILE* events) noexcept;
void select(bool retain) noexcept;
void prepare() noexcept;
void drain() noexcept;
void release(unsigned reason = 0) noexcept;
Status status() noexcept;
unsigned thermal() noexcept;
bool pressure() noexcept;
inline std::atomic<bool> measuring{}, tracking{};
}
