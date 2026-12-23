// SPDX-License-Identifier: LGPL-2.1-or-later
#include "../alprobefootprintcache.h"
#include <cassert>
#include <cstdio>
#include <thread>

int main()
{
    using namespace ALProbeFootprints;
    auto* c=get();
    assert(c);
    U time=0,calls=0;
    auto clock=[&]{return time;};
    auto scan=[&]{++calls;time+=170000;Footprint f;f.units[0]=float(calls);return f;};
    const Key k{100,256,256,0,3,2,4,0,64,96,0};
    auto use=[&](Key key,U frame=0){return c->lookup(key,frame,clock,scan).units[0];};
    assert(use(k)==1 && use(k)==1 && calls==1);
    auto replacement=k;replacement.stamp++;
    assert(use(replacement)==2 && use(k)==1);
    auto subset=k; subset.index_offset=6;
    assert(use(subset)==0 && stats.bypass==1 && calls==2);
    assert(use(subset,1)==3 && use(subset,1)==3);
    auto uv=k;uv.uv1=104;
    assert(use(uv,2)==4 && use(k,2)==1);
    auto collision=k;collision.vertices=1;
    assert(use(collision,3)==5);
    collision.uv2=128;
    assert(use(collision,3)==6 && stats.replaced>0);
    assert(use(k,4)==7);
    auto large=k;large.count=24579;
    assert(use(large,5)==0 && calls==7);
    auto empty=k;empty.stamp=0;
    assert(use(empty,6)==0 && stats.disallowed==1);
    auto fail=k;fail.stamp=9;
    assert(c->lookup(fail,7,clock,[]{return Footprint{};}).units[0]==0);
    assert(use(fail,8)==0 && stats.invalid_hits==1 && calls==7);
    std::thread second([&]{
        assert(get()!=c && stats.hits==0);
        auto result=get()->lookup(k,9,clock,scan);
        assert(result.units[0]==8);
    });
    second.join();
    assert(use(k,9)==7 && calls==8);
    std::printf("PASS proof reuse, exact range, mutation, collision, negative, budget, TLS. Cache bytes %zu\n",sizeof(Cache));
}
