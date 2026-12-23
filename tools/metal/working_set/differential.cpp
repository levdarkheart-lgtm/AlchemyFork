// SPDX-License-Identifier: LGPL-2.1-or-later
#include "versions.h"
#include <iostream>
#include <random>
#include <cstdlib>
#include <new>
#include <stdexcept>

using U = std::uint64_t;
using Values = std::vector<U>;
using State = ALNativePublication::State;
using Ptr = std::shared_ptr<const void>;
constexpr U limit = UINT64_MAX;
static int fault = -1;
void* operator new(std::size_t n)
{
    if (fault >= 0 && fault-- == 0) throw std::bad_alloc();
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

struct Observer final : ALNativePublication::Observer
{
    std::function<void(ALNativePublication::Phase)> callback;
    void nativePublicationChanged(ALNativePublication::Phase p) noexcept override { callback(p); }
};

struct Packet
{
    U id;
    Values* log;
    std::vector<Ptr> leases;
    ~Packet() { log->insert(log->end(), {300, id}); }
};

template<class Set>
struct World
{
    using R = typename Set::Resource;
    using Charge = typename R::Charge;
    static constexpr int count = 14;
    std::array<std::shared_ptr<State>, count> states;
    std::array<std::shared_ptr<Observer>, count> observers;
    std::array<U, count> serial{};
    std::array<Ptr, count> readers;
    std::array<Ptr, 48> pool;
    std::map<Weak, U, std::owner_less<>> ids;
    Values events;
    U token = 100;
    unsigned frame = UINT32_MAX-3;
    int action = 0, target = 0;
    inline static World* active;
    Set set;
    int index(U id) const
    {
        for (int i=0; i<count; ++i) if (states[i]->identity()==id) return i;
        throw std::logic_error("identity missing");
    }
    static void event(U kind, U identity, U serial, U frame, U full) noexcept
    {
        active->events.insert(active->events.end(), {100+kind,U(active->index(identity)),serial,frame,full});
    }
    World(int capacity, U budget) : set(capacity,budget,2)
    {
        active=this;
        events.reserve(4096);
        for (int i=0; i<count; ++i)
        {
            states[i]=std::make_shared<State>();
            observers[i]=std::make_shared<Observer>();
            observers[i]->callback=[this,i](auto phase){
                events.insert(events.end(), {200+U(phase),U(i)});
                if (phase!=ALNativePublication::Phase::withdrawn || !action) return;
                int op=std::exchange(action,0);
                if (op==1) set.clear();
                if (op==2) set.setByteBudget(2);
                if (op==3) states[target]->invalidate();
                if (op==4) events.push_back(admit(target,{{pool[2],3}}));
                if (op==5 || op==6)
                {
                    if (op==6) set.clear();
                    events.push_back(admit(13,{{pool[1],U(op==5 ? 2 : 88),Charge::authoritative_image}}));
                }
                if (op==7)
                {
                    action=5;
                    set.clear();
                    action=0;
                }
            };
            states[i]->observe(observers[i]);
        }
        for (int i=0; i<int(pool.size()); ++i)
        {
            pool[i]=std::make_shared<std::array<int,2>>();
            ids[pool[i]]=i+1;
        }
        // Two independent control blocks exposing the same address.
        pool[47]=Ptr(pool[0].get(),[](const void*){});
        ids[pool[47]]=48;
        set.setDiagnosticEnabled(true);
#if defined(TRIAL_PATH)
        if constexpr (std::is_same_v<Set,Candidate>) set.setAccountingTrial(true,TRIAL_PATH);
#endif
        set.setDiagnosticObserver(event);
    }
    Ptr alias(int i) const
    {
        return Ptr(pool[i],static_cast<const int*>(pool[i].get())+1);
    }
    bool seal(int i,const std::vector<R>& resources)
    {
        auto packet=std::make_shared<Packet>();
        packet->id=++token;
        packet->log=&events;
        ids[packet]=token;
        for (auto& r: resources) packet->leases.push_back(r.allocation);
        ++serial[i];
        return states[i]->publish(states[i]->revision(),packet);
    }
    bool admit(int i,const std::vector<R>& resources,int fail=-1)
    {
        auto& state=states[i];
        events.push_back(seal(i,resources));
        fault=fail;
        try
        {
            bool result=set.retain(state,serial[i],state->publication(),resources,frame);
            fault=-1;
            return result;
        }
        catch (const std::bad_alloc&)
        {
            fault=-1;
            events.push_back(999);
            return false;
        }
    }
    U step(unsigned op, unsigned i, unsigned v)
    {
        auto& state=states[i];
        target=i;
        switch (op)
        {
        case 0: set.trim(frame+=v%6); return 0;
        case 1: set.clear(); return 0;
        case 2: set.setByteBudget(v%5 ? v%140 : limit); return 0;
        case 3: return set.touch(state->identity(),serial[i]+(v%3==0),frame);
        case 4: return set.erase(state->identity(),serial[i]-(v%3==0));
        case 5: state->invalidate(); return 0;
        case 6: state->evict(); return 0;
        case 7: return set.retain(state,serial[i],state->publication(),{},frame);
        case 8: return set.retain(state,serial[i]+1,state->publication(),{},frame);
        case 9: readers[i]=state->publication(); return 0;
        case 10: readers[i].reset(); return 0;
        case 11: ++frame; return 0;
        case 12: return state->publish(state->revision()-1,pool[0]);
        case 13: return admit(i,{{pool[0],1},{pool[47],48},{alias(0),1}});
        case 14: return admit(i,{{pool[1],2,Charge::authoritative_image},{alias(1),2},{pool[1],2}});
        case 15: return admit(i,{{pool[2],limit,Charge::authoritative_image},{pool[0],1}});
        case 16: return admit(i,{{pool[2],limit,Charge::authoritative_image}});
        case 17: return admit(i,{{pool[3],4},{pool[3],5}});
        case 18: return admit(i,{{pool[3],4,static_cast<Charge>(17)}});
        case 19: return admit(i,{{{},0}});
        case 20: return admit(i,{{pool[1],0}});
        case 21: return admit(i,{});
        case 22: return admit(i,{{pool[1],2}});
        case 23: return admit(i,{{pool[2],3}});
        case 24: return set.retain({},1,pool[1],{},frame);
        case 25: return set.retain(state,0,state->publication(),{},frame);
        case 26: return set.retain(state,serial[i],pool[0],{},frame);
        case 27: return set.retain(state,serial[i]-1,state->publication(),{},frame);
        case 28: return seal(i,{});
        case 29:
        {
            auto resource=std::make_shared<int>();
            ids[resource]=++token;
            return admit(i,{{resource,42}});
        }
        default:
            std::vector<R> r;
            std::mt19937 rng(v);
            unsigned n=op<33 ? op+1 : 1+v%10;
            for (unsigned j=0;j<n;++j)
            {
                auto k=op<33 ? j : rng()%12;
                r.push_back({rng()%2 ? pool[k] : alias(k),1+k,
                             rng()%2 ? Charge::full : Charge::authoritative_image});
            }
            return admit(i,r);
        }
    }
    U owner(const Weak& ptr) const { return ids.at(ptr); }
    Values snapshot(U result)
    {
        const auto s=set.diagnosticSnapshot();
        auto& impl=*set.mImpl;
        Values out{result,s.entries,s.unique_resources,s.estimated_bytes,s.referenced_estimated_bytes,
            s.max_bytes,s.max_age,s.max_entries,s.retain_calls,s.retain_successes,s.retain_failures,
            s.retain_exceptions,s.new_retains,s.age_evictions,s.capacity_evictions,s.budget_shrink_evictions,
            s.capacity_evictions_on_success,s.capacity_evictions_on_false,s.capacity_evictions_on_exception,
            s.false_retains_with_capacity_evictions,s.oversized_sources,s.oversized_resources,
            s.invalid_resources,s.resource_size_conflicts,s.entry_disabled_rejections,s.touch_calls,
            s.touch_hits,s.touch_missing_identity,s.touch_serial_mismatch,s.touch_publication_mismatch,
            s.logical_bytes,s.high_water_bytes,s.duplicate_touches,s.explicit_evictions,s.stale_removals,
            s.replacements,s.clear_removals,s.withdrawals,s.invalidated_entries,s.trim_calls,s.remove_calls,
            impl.lookup.size(),frame,token};
        for (int j=0;j<4;++j) out.insert(out.end(),{s.capacity_events[j],s.capacity_rejections[j]});
        for (int i=0;i<count;++i)
        {
            auto& p=states[i]->publication();
            out.insert(out.end(),{serial[i],states[i]->dirty(),states[i]->revision(),p?owner(p):0,
                                  readers[i]?owner(readers[i]):0,U(states[i].use_count())});
        }
        for (auto& p:pool) out.push_back(p.use_count());
        for (auto it=impl.entries.begin();it!=impl.entries.end();++it)
        {
            auto& e=*it;
            if (impl.lookup.at(e.state->identity())!=it) throw std::logic_error("broken identity index");
            out.insert(out.end(),{U(index(e.state->identity())),e.serial,e.frame,owner(e.publication),
                                  e.publication.expired(),e.resources.size()});
            for (auto& r:e.resources) out.insert(out.end(),{owner(r.allocation),r.bytes,U(r.charge)});
        }
        std::vector<std::array<U,5>> rows;
        for (auto& [k,r]:impl.resources)
            rows.push_back({owner(k),r.references,r.full_references,r.bytes,k.expired()});
        std::sort(rows.begin(),rows.end());
        for (auto& row:rows) out.insert(out.end(),row.begin(),row.end());
        out.insert(out.end(),events.begin(),events.end());
        events.clear();
        return out;
    }
    void cleanup()
    {
        action=0;
        set.clear();
        for (auto& s:states) s->evict();
        readers={};
        pool={};
        for (auto& [k,v]:ids) if (!k.expired()) throw std::logic_error("surviving lease");
    }
};
static U checks=0;
static void check(Values a,Values b)
{
    ++checks;
    if (a!=b)
    {
        std::cerr<<"mismatch at operation "<<checks<<" field "
                 <<std::mismatch(a.begin(),a.end(),b.begin(),b.end()).first-a.begin()<<"\n";
        std::exit(1);
    }
}
int main()
{
    int failures=0;
    for (int n=0;n<10;++n)
    {
        World<Reference> a(4,64);
        World<Candidate> b(4,64);
        auto inject=[&](auto& world){
            return world.snapshot(world.admit(0,{{world.pool[0],1},{world.pool[1],2},{world.pool[2],3}},n));
        };
        check(inject(a),inject(b));
        failures+=a.set.stats().retain_exceptions;
        a.cleanup(); b.cleanup(); check(a.snapshot(0),b.snapshot(0));
    }
    if (failures<5) return 2;
    // A provisional ledger partially populated before bad_alloc must be
    // detached before old owners can publish into the live set again.
    for (int n=0;n<5;++n)
    {
        World<Reference> a(4,64);
        World<Candidate> b(4,64);
        check(a.snapshot(a.step(23,0,0)),b.snapshot(b.step(23,0,0)));
        a.action=b.action=5;
        auto inject=[&](auto& world){
            return world.snapshot(world.admit(1,{{world.pool[0],1},{world.pool[1],2}},n));
        };
        check(inject(a),inject(b));
        failures+=a.set.stats().retain_exceptions;
        a.cleanup(); b.cleanup(); check(a.snapshot(0),b.snapshot(0));
    }
    std::cout<<"one-shot bad_alloc cases="<<failures<<"\n";
    for (int action=1;action<=7;++action)
    {
        World<Reference> a(2,64);
        World<Candidate> b(2,64);
        auto run=[&](int op,int i){check(a.snapshot(a.step(op,i,0)),b.snapshot(b.step(op,i,0)));};
        run(23,0); run(22,1); run(22,2); run(11,0);
        a.action=b.action=action; run(22,2);
        if (a.action || b.action) return 3;
        run(0,0); run(1,0);
        a.cleanup(); b.cleanup(); check(a.snapshot(0),b.snapshot(0));
    }
    for (unsigned seed:{0u,140u,70319u,20261223u,0xdeadbeefu,0xf00dcafeu})
    {
        std::mt19937 rng(seed);
        World<Reference> a(seed==0?0:6,128);
        World<Candidate> b(seed==0?0:6,128);
        for (int n=0;n<30000;++n)
        {
            unsigned op=rng()%60, i=rng()%13, v=rng();
            a.action=b.action=(rng()%12 ? 0 : 1+rng()%7);
            check(a.snapshot(a.step(op,i,v)),b.snapshot(b.step(op,i,v)));
        }
        a.cleanup(); b.cleanup(); check(a.snapshot(0),b.snapshot(0));
        std::cout<<"seed="<<seed<<" operations=30000 cumulative_checks="<<checks<<"\n";
    }
    std::cout<<"PASS checks="<<checks<<" mismatches=0\n";
}
