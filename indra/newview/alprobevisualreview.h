// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include "../almetal/almetalresource.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <vector>

// The one render owner enters this path only after the clean and native
// timing windows. Readbacks are synchronous, deliberately intrusive and
// limited to anonymized probes and pre-UI images.
namespace ALProbeReview
{
using N = std::uint64_t;
struct Review
{
    std::FILE* output = nullptr;
    unsigned phase=0, bookmark=0, seen=0;
    bool take_main=false;
    N failures=0, bytes=0;
    std::array<N,32> ids{}, transactions{};
    bool curve=false, sample=false, repeat=false;
    std::array<N,32> second{};
    bool on() const { return output && (curve ? sample : phase==86 || phase==87); }
    bool include(N id, N tx)
    {
        if (!on() || !id || !tx) return false;
        for (unsigned i=0;i<ids.size();++i)
        {
            if (ids[i]==0 && (curve ? (phase==57 || phase==86) : phase==86)) ids[i]=id;
            if (ids[i]!=id) continue;
            if (!transactions[i]) transactions[i]=tx;
            repeat=false;
            if (transactions[i]==tx) return true;
            if (!curve) return false;
            if (!second[i]) second[i]=tx;
            repeat=true;
            return second[i]==tx;
        }
        return false;
    }
    void write(const ALMetalDevice* device,const ALMetalTexture* texture,N kind,N frame,
               N id=0,N tx=0,unsigned face=0,unsigned mip=0,unsigned slice=0) noexcept
    {
        if (!on()) return;
        try
        {
            if (!device || !texture || mip>=texture->descriptor().mipmap_level_count)
            { ++failures; return; }
            const auto w=texture->width(mip), h=texture->height(mip);
            const N b=texture->bytesPerPixel();
            if (!w || !h || !b || b>16 || w>8192 || h>8192 ||
                N(w)*h*b>(128ULL<<20) || bytes+N(w)*h*b>(3ULL<<30))
            { ++failures; return; }
            std::vector<unsigned char> data(N(w)*h*b);
            if (!texture->readback(*device,mip,slice,{0,0,w,h},data.data(),w*b))
            { ++failures; return; }
            const N meta[]{kind,phase+(kind<=4 && repeat ? 100u : 0u),id,tx,face,mip,unsigned(texture->descriptor().format),w,h,b,frame,slice};
            if (std::fwrite(meta,sizeof(meta),1,output)!=1 ||
                std::fwrite(data.data(),data.size(),1,output)!=1)
            { ++failures; return; }
            bytes+=data.size();
        }
        catch (...) { ++failures; }
    }
};
inline Review review;
}
