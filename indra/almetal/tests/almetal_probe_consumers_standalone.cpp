// SPDX-License-Identifier: LGPL-2.1-or-later
#include "../almetalprobeconsumers.h"
#include "../almetalprobeintervention.h"
#include <cassert>
#include <vector>
#include <unistd.h>
#include <sys/stat.h>

int main()
{
    namespace C=ALProbeConsumers;
    namespace I=ALProbeIntervention;
    namespace R=ALResidencyCensus;
    static_assert(I::parse("feasibility")==I::Mode::feasibility);
    static_assert(I::parse("preview64")==I::Mode::invalid); // internal windows only
    static_assert(C::levels(2048,1024,12,128)==4);
    static_assert(C::levels(64,128,8,128)==0);
    static_assert(C::levels(1024,512,9,64)==0);
    static_assert(C::levels(0,512,10,64)==0);
    for (unsigned m=0;m<unsigned(I::Mode::invalid);++m)
    for (unsigned step=0;step<16;++step)
    {
        auto p=I::admitted(I::Mode(m),step&1,step&2,step&4,step&8);
        const bool active=(step&7)==1 && m>=unsigned(I::Mode::preview256) && m<=unsigned(I::Mode::protect);
        assert(bool(p.previewLimit(0))==active);
        if (active && p.mode==I::Mode::protect)
            assert(p.previewLimit(0)==128 && p.previewLimit(I::normal)==256);
    }
    I::Audit audit;
    audit.reset(1);
    audit.add(35,1,4096,I::bound);
    audit.add(35,1,4096,I::bound);
    audit.add(35,2,8192,I::bound);
    assert(audit.counts[I::bound].n==2 && audit.counts[I::bound].bytes==12288);
    audit.add(35,1,4096,I::substituted);
    audit.add(35,2,8192,I::planned);
    assert(audit.counts[I::partial].n==0);
    audit.add(35,1,4096,I::planned);
    audit.add(35,2,8192,I::substituted);
    audit.add(35,2,8192,I::planned);
    assert(audit.counts[I::partial].n==2 && audit.counts[I::partial].bytes==12288);
    audit.reset(2);
    assert(!audit.counts[I::partial].n);
    auto* a1=audit.entry(12,1);
    auto* a2=audit.entry(12+I::Audit::capacity,1);
    assert(a1 && a2 && a1!=a2);
    for (unsigned i=0;i<20;++i)
    {
        audit.note(a1,1024,i%I::roles);
        audit.note(a1,1024,I::selected);
        audit.note(a1,1024,I::substituted);
        audit.note(a2,2048,I::planned);
    }
    for (unsigned i=0;i<I::roles;++i) assert(audit.counts[i].n==1);
    assert(audit.counts[I::selected].bytes==1024 && !audit.counts[I::partial].n);
    audit.add(12,1,1024,I::planned);
    assert(audit.counts[I::partial].bytes==1024 && !audit.overflow);
    audit.reset(3);
    audit.note(a1,1024,I::selected);
    assert(audit.overflow==1 && !audit.counts[I::selected].n);
    assert(!C::active() && !R::active && !C::open(nullptr));
    auto* out=std::tmpfile();
    assert(out);
    auto* check=fdopen(dup(fileno(out)),"r");
    assert(check && C::open(out));
    std::vector<std::thread> writers;
    for (unsigned n=1;n<5;++n)
        writers.emplace_back([n]{
            for(unsigned q=0;q<5000;++q)
            {
                R::Packet p(2,C::active());
                assert(p);
                p[0]={20,n,q,1,0,0,0,0};
                p[1]={21,n,q,1,0,0,0,0};
            }
        });
    for (auto& t:writers) t.join();
    auto* stream=C::active();
    C::close();
    assert(!C::active() && !R::active && !R::stream);
    for (int j=0;j<1000 && stream->drained.load()!=40000;++j) usleep(1000);
    assert(stream->drained==40000 && stream->dropped==0);
    for(int j=0;j<1000;++j)
    {
        struct stat info{}; if (!fstat(fileno(check),&info) && info.st_size==off_t(40001*sizeof(R::Row))) break;
        usleep(1000);
    }
    std::rewind(check);
    R::Row a{},b{};
    for (unsigned j=0;j<20000;++j)
    {
        assert(std::fread(&a,sizeof(a),1,check)==1 && std::fread(&b,sizeof(b),1,check)==1);
        assert(a.kind==20 && b.kind==21 && a.a==b.a && a.b==b.b);
    }
    assert(std::fread(&a,sizeof(a),1,check)==1 && a.kind==99 && a.a==40000 && !a.c);
    std::fclose(check);
    std::puts("PASS modes, mip policies, alias generations, concurrent plan packets, shutdown");
}
