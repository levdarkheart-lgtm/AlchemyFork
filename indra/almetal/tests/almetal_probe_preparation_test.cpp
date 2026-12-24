// SPDX-License-Identifier: LGPL-2.1-or-later
#include "../almetalprobepreparation.h"
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <random>

namespace
{
namespace P=ALProbePreparation;
using Matrix=std::array<float,16>;
constexpr Matrix eye{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
constexpr P::Box unit{{-1,-1,-1},{1,1,1},true};
struct Reset { ~Reset() { P::configure(false,{}); } };
}

TEST_CASE("Only admitted ordinary captures may prune bindings and prepare bounds", "[probe-preparation]")
{
    Reset reset;
    REQUIRE(P::options("bad")==0);
    P::configure(false,"all");
    REQUIRE_FALSE(P::table());
    P::configure(true,"off");
    REQUIRE_FALSE(P::table());
    {
        P::Face off(true,256);
        REQUIRE(P::slots(1,32,1)==32);
    }
    P::configure(true,"all");
    REQUIRE(P::table());
    REQUIRE_FALSE(P::current);
    P::Face capture(true,256);
    for (unsigned n=1;n<=32;++n) REQUIRE(P::slots(n,32,1)==n);
    for (unsigned n=1;n<=8;++n) REQUIRE(P::slots(n,8,2)==n);
    REQUIRE(P::slots(0,8,2)==8);
    REQUIRE(P::slots(9,8,2)==8);
    {
        P::Face hero(false,128);
        REQUIRE_FALSE(P::current);
        REQUIRE(P::slots(1,32,1)==32);
    }
    REQUIRE(P::current==&capture.stats);
    REQUIRE(capture.stats.avoided==552);
}

TEST_CASE("A face-boundary, near crossing, thin occluder or subpixel contributor stays visible", "[probe-preparation]")
{
    auto m=eye;
    P::Stats p;
    p.edge=256;
    REQUIRE_FALSE(p.reject(unit,m.data(),3,true));
    m[12]=2;
    REQUIRE_FALSE(p.reject(unit,m.data(),3,true));
    m[12]=2.01f;
    REQUIRE(p.reject(unit,m.data(),3,true));
    REQUIRE(p.outOpaque==1);
    m[15]=0; m[11]=1;
    REQUIRE_FALSE(p.reject(unit,m.data(),3,true));
    m=eye;
    P::Box small{{0,0,0},{.001f,.001f,.001f},true};
    REQUIRE_FALSE(p.reject(small,m.data(),3,false));
    REQUIRE(p.bins[0]==1);
    REQUIRE(P::project(small,m.data(),512).pixels==4*P::project(small,m.data(),256).pixels);
    small.hi[0]=100;
    REQUIRE_FALSE(p.reject(small,m.data(),3,true));
    m[12]=500;
    m[6]=std::numeric_limits<float>::quiet_NaN();
    REQUIRE_FALSE(p.reject(small,m.data(),3,true));
    REQUIRE_FALSE(p.reject({},eye.data(),3,true));
}

TEST_CASE("Entire indexed union and immutable publication identity govern clipping", "[probe-preparation]")
{
    Reset reset;
    P::configure(true,"filter");
    P::Stats p;
    P::Key k{19,123,72,86,0,3,0,3,2};
    float vertices[12]{2,0,0,0, 3,1,1,0, 0,0,0,0};
    std::uint16_t indices[3]{0,1,2};
    const auto make=[&] {
        return P::measure(k,reinterpret_cast<unsigned char*>(vertices),sizeof(vertices),
                          reinterpret_cast<unsigned char*>(indices),sizeof(indices));
    };
    auto* a=p.bounds(k,make);
    REQUIRE(a);
    REQUIRE(a->valid);
    REQUIRE_FALSE(P::project(*a,eye.data(),256).outside);
    REQUIRE(p.bounds(k,make)==a);
    REQUIRE(p.hits==1);
    indices[2]=0;
    ++k.stamp; ++k.index;
    REQUIRE(P::project(*p.bounds(k,make),eye.data(),256).outside);
    ++k.vertex;
    vertices[0]=0;
    REQUIRE_FALSE(P::project(*p.bounds(k,make),eye.data(),256).outside);
    auto h=k;
    ++h.id;
    REQUIRE_FALSE(h==k);
    ++k.index;
    indices[0]=3;
    REQUIRE_FALSE(p.bounds(k,make)->valid);
    REQUIRE(p.collisions>0);
    indices[0]=0;
    k.stride=4;
    REQUIRE_FALSE(make().valid);
    k.stride=2;
    k.first=~0u;
    REQUIRE_FALSE(make().valid);
    k.first=0;
    vertices[0]=std::numeric_limits<float>::infinity();
    REQUIRE_FALSE(make().valid);
    p.budget=0;
    REQUIRE_FALSE(p.bounds(h,make));
    P::configure(false,{});
    REQUIRE_FALSE(p.bounds(k,make));
}

TEST_CASE("A rejected local box cannot cross the face for any tested corner", "[probe-preparation]")
{
    std::mt19937 rng(140);
    std::uniform_real_distribution<float> d(-10,10);
    unsigned outside=0,unexpected=0;
    for (int i=0;i<20000;++i)
    {
        Matrix m;
        for (auto& f:m) f=d(rng);
        m[12]*=4;
        if (!P::project(unit,m.data(),256).outside) continue;
        ++outside;
        unsigned shared=31;
        for (unsigned corner=0;corner<8;++corner)
        {
            float clip[4];
            for (unsigned r=0;r<4;++r)
                clip[r]=m[12+r]+(corner&1 ? m[r] : -m[r])+
                        (corner&2 ? m[4+r] : -m[4+r])+(corner&4 ? m[8+r] : -m[8+r]);
            const float x=clip[0],y=clip[1],w=clip[3];
            shared&=(x>w) | ((x<-w)<<1) | ((y>w)<<2) | ((y<-w)<<3) | ((w<0)<<4);
        }
        unexpected+=!shared;
    }
    REQUIRE(outside>100);
    REQUIRE(unexpected==0);
}
