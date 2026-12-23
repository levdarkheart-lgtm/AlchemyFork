// SPDX-License-Identifier: LGPL-2.1-or-later
// Counters and clocks run in separate executables. No viewer or GPU required.
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <memory>
#include <new>
#include <algorithm>
#include <malloc/malloc.h>

using U = std::uint64_t;
struct Counts
{
    U searches{}, hints{}, compares{}, allocations{};
    long net{}, high{};
} counts;
#ifdef COUNT_OPERATIONS
void* operator new(std::size_t n)
{
    if (void* p=std::malloc(n?n:1))
    {
        ++counts.allocations;
        counts.net+=malloc_size(p);
        counts.high=std::max(counts.high,counts.net);
        return p;
    }
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { counts.net-=malloc_size(p); std::free(p); }
void operator delete(void* p, std::size_t) noexcept { ::operator delete(p); }
template<class K> struct Less
{
    bool operator()(const K& a,const K& b) const noexcept
    {
        ++counts.compares;
        return a.owner_before(b);
    }
};
template<class K,class V> struct CountedMap : std::map<K,V,Less<K>>
{
    using Base=std::map<K,V,Less<K>>;
    auto find(const K& k) { ++counts.searches; return Base::find(k); }
    auto lower_bound(const K& k)
    {
        ++counts.searches;
        auto at=Base::lower_bound(k);
        if (at!=Base::end()) ++counts.compares; // caller's reverse owner_before
        return at;
    }
    V& operator[](const K& k) { ++counts.searches; return Base::operator[](k); }
    auto try_emplace(typename Base::iterator hint,const K& k)
    { ++counts.hints; return Base::try_emplace(hint,k); }
};
#endif
#include "versions.h"
using Ptr=std::shared_ptr<const void>;
using State=ALNativePublication::State;
using Clock=std::chrono::steady_clock;
struct Callback final : ALNativePublication::Observer
{
    std::function<void()> run;
    void nativePublicationChanged(ALNativePublication::Phase p) noexcept override
    {
        if (p==ALNativePublication::Phase::withdrawn) run();
    }
};
struct Input
{
    struct Resource { unsigned id; U size; int image; };
    unsigned frame, state;
    std::vector<Resource> resources;
};
static std::vector<Input> capture;
static void load(const char* path)
{
    std::ifstream in(path);
    for (std::string line;std::getline(in,line);)
    {
        std::istringstream row(line);
        Input value;
        if (!(row>>value.frame>>value.state)) std::abort();
        Input::Resource r;
        while (row>>r.id>>r.size>>r.image) value.resources.push_back(r);
        capture.push_back(std::move(value));
    }
    if (capture.empty()) std::abort();
}
template<class T> void run(const char* version,int round,const std::string& kind)
{
    using R=typename T::Resource;
    using Charge=typename R::Charge;
    const bool replay=kind=="capture", unique=kind=="unique", mixed=kind=="mixed";
    const bool pressure=kind=="capacity", rotation=kind=="age", remove=kind=="trim";
    const bool unchanged=kind=="unchanged", touch=kind=="touch";
    constexpr unsigned batch=1200, resident=3*batch;
    const unsigned n=replay?capture.size():remove?resident:touch||unchanged?150000:24000;
    const unsigned lead=replay?0:resident;
    const unsigned total=lead+n;
    unsigned owners=unique?6*total:16384, producers=total;
    if (replay)
        for (auto& row:capture)
        {
            producers=std::max(producers,1+row.state);
            for (auto& r:row.resources) owners=std::max(owners,1+r.id);
        }
    std::vector<Ptr> pool(owners);
    for (auto& p:pool) p=std::make_shared<int>();
    std::vector<std::shared_ptr<State>> states(producers);
    for (auto& p:states) p=std::make_shared<State>();
    struct Request { unsigned state, frame; Ptr packet; std::vector<R> resources; };
    std::vector<Request> requests(total);
    for (unsigned i=0;i<total;++i)
    {
        Request& req=requests[i];
        if ((touch||unchanged||remove) && i>=lead) continue;
        req.state=replay?capture[i].state:i;
        req.frame=replay?capture[i].frame:i/batch;
        req.packet=std::make_shared<int>();
        if (replay)
        {
            for (auto& r:capture[i].resources)
                req.resources.push_back({pool[r.id],r.size,r.image?Charge::authoritative_image:Charge::full});
            continue;
        }
        for (unsigned j=0;j<6;++j)
        {
            // Age rotation includes geometry churn as well as shared images.
            unsigned k=unique?6*i+j:((rotation && j<2 ? i%4800 : i%1800)*6+j)*2503%16384;
            req.resources.push_back({pool[k],U(256+k%8192),
                mixed && j>=2 ? Charge::authoritative_image : Charge::full});
        }
        if (mixed && i%4==0) req.resources.push_back({req.resources[3].allocation,req.resources[3].bytes});
    }
    auto observer=std::make_shared<Callback>();
    T set(pressure?resident:8192,4ull<<30,pressure?UINT32_MAX:2);
    auto admit=[&](unsigned i){
        const auto& req=requests[i];
        auto& state=states[req.state];
        if (!state->publish(state->revision(),req.packet)) std::abort();
        return set.retain(state,i+1,state->publication(),req.resources,req.frame);
    };
    U callbacks=0;
    if (pressure)
    {
        // Reenter the ledger from an eviction, touching the newest admitted entry.
        observer->run=[&]{
            unsigned i=resident-1+callbacks++;
            if (!set.touch(states[i]->identity(),i+1,1+i/batch)) std::abort();
        };
        for (auto& p:states) p->observe(observer);
    }
    for (unsigned i=0;i<lead;++i) if (!admit(i)) std::abort();
    const auto initial=set.stats();
    U success=0;
    counts={};
    const auto start=Clock::now();
    const U t=clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID);
    if (remove) set.trim(10);
    else if (touch)
        for (unsigned i=0;i<n;++i) success+=set.touch(states[i%lead]->identity(),1+i%lead,3);
    else if (unchanged)
        for (unsigned i=0;i<n;++i)
        {
            const unsigned j=i%lead;
            success+=set.retain(states[j],1+j,states[j]->publication(),requests[j].resources,3);
        }
    else
        for (unsigned i=lead;i<total;++i)
        {
            if (rotation && i%batch==0) set.trim(i/batch);
            success+=admit(i);
        }
    const U cpu=clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID)-t;
    const auto wall=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
    const Counts c=counts;
    const auto s=set.stats();
    if ((!remove && success!=n) || (pressure && callbacks!=n)) std::abort();
    observer.reset();
    std::cout<<round<<','<<version<<','<<kind<<','<<n<<','<<success<<','<<cpu<<','<<wall<<','
        <<s.retain_calls-initial.retain_calls<<','<<s.new_retains-initial.new_retains<<','
        <<s.touch_calls-initial.touch_calls<<','<<s.age_evictions-initial.age_evictions<<','
        <<s.capacity_evictions-initial.capacity_evictions<<','<<callbacks<<','<<c.searches<<','
        <<c.hints<<','<<c.compares<<','<<c.allocations<<','<<c.high<<','<<c.net<<','
        <<s.entries<<','<<s.estimated_bytes<<','<<s.referenced_estimated_bytes<<'\n';
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    load(argv[1]);
    std::cout<<"round,variant,workload,operations,success,cpu_ns,wall_ns,retains,admissions,touches,"
                 "age,capacity,callbacks,searches,hints,comparisons,allocations,peak_delta,net_delta,"
                 "entries,charged,referenced\n";
    for (int i=0;i<=std::atoi(argv[2]);++i)
        for (auto name:{"touch","unchanged","shared","unique","age","trim","mixed","capacity","capture"})
        {
            if (i%2) run<Candidate>("B",i,name);
            run<Reference>("A",i,name);
            if (!(i%2)) run<Candidate>("B",i,name);
            std::cout.flush();
        }
}
