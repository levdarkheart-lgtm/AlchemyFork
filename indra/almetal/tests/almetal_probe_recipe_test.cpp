// SPDX-License-Identifier: LGPL-2.1-or-later
#include "../almetalproberecipe.h"
#include "../almetalprobepreparation.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

TEST_CASE("A secondary recipe requires every current resource and exact producer stamp","[probe-preparation]")
{
    using namespace ALProbePreparation;
    Recipe<int> r;
    r.from={102,4,8,7,9,444,2,1,6,6};
    auto v=std::make_shared<int>(1);
    auto i=std::make_shared<int>(2);
    auto m=std::make_shared<int>(3);
    r.inputs={v,i,m};
    std::vector<std::shared_ptr<const void>> command;
    const auto retain=[&](auto item) { command.emplace_back(std::move(item)); };
    for (auto k:{&Producer::id,&Producer::revision,&Producer::layout,&Producer::flavor,
                 &Producer::buffer,&Producer::stamp,&Producer::vertices,&Producer::indices})
    {
        auto stale=r.from;
        ++(stale.*k);
        CHECK_FALSE(r.restore(stale,retain));
    }
    auto moved=r.from;
    ++moved.first;
    CHECK_FALSE(r.restore(moved,retain));
    moved=r.from;
    ++moved.count;
    CHECK_FALSE(r.restore(moved,retain));
    CHECK(command.empty());
    REQUIRE(r.restore(r.from,retain));
    REQUIRE(command.size()==3);
    m.reset();
    CHECK_FALSE(r.inputs.back().expired());
    command.clear();
    CHECK(r.inputs.back().expired());
    m=std::make_shared<int>(3);
    CHECK_FALSE(r.restore(r.from,retain));
    CHECK(command.empty());
    CHECK(v.use_count()==1);
    CHECK(i.use_count()==1);
    r.inputs.assign(35,m);
    CHECK_FALSE(r.restore(r.from,retain));
}

TEST_CASE("A forward shadow consumer cannot disappear after its pass registered shared inputs","[probe-preparation]")
{
    using namespace ALProbePreparation;
    for (U mask:{U(filter),U(all),U(prepared)})
    {
        CHECK(mayFilter(mask,true,3,false,false,false));
        CHECK_FALSE(mayFilter(mask,true,3,true,false,false));
        CHECK_FALSE(mayFilter(mask,true,3,true,true,false));
        CHECK_FALSE(mayFilter(mask,true,3,false,true,false));
        CHECK_FALSE(mayFilter(mask,true,3,false,false,true));
        CHECK_FALSE(mayFilter(mask,false,3,false,false,false));
        CHECK_FALSE(mayFilter(mask,true,0,false,false,false));
    }
    CHECK_FALSE(mayFilter(0,true,3,false,false,false));
    static int cleaned=0;
    cleaned=0;
    releaseRecipes=[] { ++cleaned; };
    configure(false,{});
    configure(false,{});
    CHECK(cleaned==1);
}
