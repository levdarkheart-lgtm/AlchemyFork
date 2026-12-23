// SPDX-License-Identifier: LGPL-2.1-or-later
// clang++ -std=c++20 -fsanitize=address,undefined -O1 -g <file> -o /tmp/probe-policy
#include "../almetalprobeintervention.h"
#include <cassert>
#include <cstdio>
#include <thread>
#include <stdexcept>
using namespace ALProbeIntervention;
int main()
{
    static_assert(parse("baseline")==Mode::baseline);
    static_assert(parse("irr_texture_substitution")==Mode::irradiance);
    static_assert(parse("both_texture_substitution")==Mode::both);
    static_assert(parse("rad_texture_substitution")==Mode::radiance);
    static_assert(parse("declaration_control")==Mode::declaration);
    static_assert(parse("candidate")==Mode::candidate);
    static_assert(parse("automatic")==Mode::automatic);
    static_assert(parse("")==Mode::invalid && parse("other")==Mode::invalid);
    for (unsigned m = 0; m <= unsigned(Mode::invalid); ++m)
    for (unsigned mask = 0; mask < 16; ++mask)
    {
        const auto p = admitted(Mode(m), mask&1, mask&2, mask&4, mask&8);
        const bool eligible = (mask & 7) == 1;
        const bool rad = mask&8;
        assert((p.pass != Pass::other)==eligible);
        assert(p.substitute()==(eligible && (m==2 || m==(rad?3:1))));
        assert(p.simplify()==(eligible && m==4 && !rad));
    }
    assert(requested==Mode::baseline && current.pass==Pass::other && !recording.load());
    storage() = std::make_unique<Audit>();
    requested = Mode::both;
    try
    {
        Capture transaction(admitted(requested,true,false,false,false));
        Observe first(100);
        auto* const initial = audit;
        assert(initial && current.substitute());
        requested = Mode::baseline;
        assert(current.substitute());
        {
            Capture nested({});
            Observe second(101);
            assert(!current.substitute() && !audit);
        }
        assert(current.substitute() && audit==initial);
        std::thread other([] { assert(!audit && current.pass==Pass::other && !storage()); });
        other.join();
        for (auto k : {selected,bound,planned})
        {
            for (int i=0; i<10; ++i) audit->add(12,1,16,k);
            audit->add(12,2,64,k);
            audit->add(13,1,128,k);
            assert(audit->counts[k].n==3 && audit->counts[k].bytes==208);
        }
        audit->add(0,0,10,base);
        assert(audit->overflow==1);
        throw std::runtime_error("aborted");
    }
    catch (const std::runtime_error&) {}
    assert(!audit && current.pass==Pass::other);
    {
        Capture restored(admitted(requested,true,false,false,true));
        Observe observed(101);
        assert(!current.substitute() && audit && !audit->overflow && !audit->counts[selected].n);
        audit->add(12,1,16,selected);
        assert(audit->counts[selected].n==1 && audit->counts[selected].bytes==16);
        audit->output = std::tmpfile();
        assert(audit->output);
        audit->lead = true;
        audit->reset(102);
        audit->emit({1,1,1});
        audit->reset(103);
        audit->emit({2,2,2});
        assert(audit->detail_rows==1 && !audit->detail && !audit->errors);
        std::fclose(audit->output);
    }
    storage().reset();
    std::puts("PASS modes, exclusions, pass, scope, abort, TLS, alias, generation, invalid, bounded output");
}
