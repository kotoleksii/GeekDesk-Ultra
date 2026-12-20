#include "InstallerCore.h"
#include <openssl/evp.h>
#include <cassert>
#include <iostream>
#include <vector>
using namespace geekdesk_loader;
struct Sha {
    EVP_MD_CTX* ctx=EVP_MD_CTX_new();
    ~Sha(){EVP_MD_CTX_free(ctx);}
    void reset(){assert(EVP_DigestInit_ex(ctx,EVP_sha256(),nullptr));}
    void update(const uint8_t* p,size_t n){assert(EVP_DigestUpdate(ctx,p,n));}
    void finish(uint8_t* out){unsigned n;assert(EVP_DigestFinal_ex(ctx,out,&n)&&n==32);}
};
struct Fake {
    std::vector<uint8_t> mem=std::vector<uint8_t>(kFlashBytes,0x5a);
    bool allow=true; int writes=0, reads=0, failWrite=-1, failRead=-1, revoke=-1, corruptWrite=-1;
    DeploymentPlan p;
    explicit Fake(DeploymentPlan plan):p(plan){}
    bool authorized()const{return allow;}
    bool writeSector(uint32_t a,const uint8_t* d){
        assert(allow && (sectorIn(p.appStage,a)||sectorIn(p.fsStage,a)||sectorIn(p.fsTarget,a)));
        const int i=writes++;
        if(i==failWrite){memset(mem.data()+a,0xff,4096);memcpy(mem.data()+a,d,17);return false;}
        memcpy(mem.data()+a,d,4096);if(i==corruptWrite)mem[a+42]^=1;return true;
    }
    bool read(uint32_t a,uint8_t* d,size_t n){assert(allow && a<=mem.size() && n<=mem.size()-a);if(reads++==failRead)return false;memcpy(d,mem.data()+a,n);return true;}
    void checkpoint(){if(writes==revoke)allow=false;}
    bool untouched(Range r)const{for(uint32_t i=r.start;i<r.end;++i)if(mem[i]!=0x5a)return false;return true;}
};
static void pin(const std::vector<uint8_t>& v,uint8_t* d){Sha h;h.reset();h.update(v.data(),v.size());h.finish(d);}
int main(){
    unsigned n=0;
#define CHECK(x) do{assert(x);++n;}while(false)
    Facts f{kFlashBytes,kFlashBytes,282928,2101248,20000};
    // Deliberately unaligned payload to exercise erased padding.
    std::vector<uint8_t> app(578497,0x23),fs(kFsBytes,0x82); app[0]=0xe9;
    uint8_t ap[32],fp[32]; pin(app,ap);pin(fs,fp);
    auto p=planDeployment(f,app.size(),fs.size());
    CHECK(installerGeometry(p,app.size()));
    auto bad=p;bad.fsTarget.start-=4096;CHECK(!installerGeometry(bad,app.size()));
    bad=p;bad.fsStage.start=0;CHECK(!installerGeometry(bad,app.size()));
    bad=p;bad.appStage.end+=4096;CHECK(!installerGeometry(bad,app.size()));
    CHECK(!sectorIn({4096,0},0));CHECK(!sectorIn({0,2048},0));CHECK(!sectorIn(p.appStage,p.appStage.end));
    CHECK(!sectorIn(p.appStage,p.appStage.start+1));CHECK(!sectorIn(p.appStage,0xffffffff));
    auto send=[&](Installer<Fake,Sha>& i,const std::vector<uint8_t>& v){
        for(size_t off=0;off<v.size();){size_t c=v.size()-off<513?v.size()-off:513;if(!i.feed(v.data()+off,c))return false;off+=c;}
        return i.finishImage();
    };
    auto stage=[&](Installer<Fake,Sha>& i){return i.begin(f,app.size(),ap,fp)&&i.startImage(false)&&send(i,app)&&i.startImage(true)&&send(i,fs);};
    SectorBuffer buf;
    {
        Fake io(p);Installer<Fake,Sha> i(io,buf); CopyProposal c{1,2,3};
        CHECK(stage(i));CHECK(i.phase()==InstallPhase::Staged);CHECK(io.untouched(p.fsTarget));
        CHECK(io.untouched(p.loader));CHECK(io.untouched({p.fsTarget.end,kFlashBytes}));
        CHECK(i.copyFilesystem());CHECK(i.phase()==InstallPhase::FsReady);
        CHECK(i.prepareCommit(c));CHECK(c.source==p.appStage.start&&c.destination==0&&c.bytes==app.size());
        CHECK(i.phase()==InstallPhase::CommitPrepared);CHECK(io.untouched(p.loader));CHECK(io.untouched({p.fsTarget.end,kFlashBytes}));
        CHECK(!i.prepareCommit(c));CHECK(c.bytes==0);
    }
    {Fake io(p);io.allow=false;Installer<Fake,Sha> i(io,buf);CHECK(!i.begin(f,app.size(),ap,fp));CHECK(io.writes==0);}
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(i.begin(f,app.size(),ap,fp));CHECK(!i.startImage(true));CHECK(io.writes==0);}
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(i.begin(f,app.size(),ap,fp));CHECK(i.startImage(false));CHECK(!i.feed(app.data(),app.size()+1));CHECK(io.writes==0);}
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(i.begin(f,app.size(),ap,fp));CHECK(i.startImage(false));CHECK(i.feed(app.data(),7));CHECK(!i.finishImage());CHECK(io.writes==0);}
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(i.begin(f,app.size(),ap,fp));CHECK(i.startImage(false));uint8_t b=0;CHECK(!i.feed(&b,1));CHECK(io.writes==0);}
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(i.begin(f,app.size(),ap,fp));CHECK(i.startImage(false));app[100]^=1;CHECK(!send(i,app));app[100]^=1;CHECK(io.untouched(p.fsTarget));}
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(i.begin(f,app.size(),ap,fp));CHECK(i.startImage(false));CHECK(send(i,app));CHECK(i.startImage(true));fs[100]^=1;CHECK(!send(i,fs));fs[100]^=1;CHECK(io.untouched(p.fsTarget));}
    const int appSectors=roundSector(app.size())/4096,fsSectors=kFsBytes/4096;
    // Representative interruption points for every phase, including the final sector.
    for(int cut: {0,1,appSectors-1,appSectors,appSectors+1,appSectors+fsSectors-1}){
        Fake io(p);io.failWrite=cut;Installer<Fake,Sha> i(io,buf);CHECK(!stage(i));CHECK(i.phase()==InstallPhase::Failed);
        CHECK(io.untouched(p.loader));CHECK(io.untouched(p.fsTarget));CHECK(io.untouched({p.fsTarget.end,kFlashBytes}));
        CopyProposal c{};CHECK(!i.prepareCommit(c));CHECK(c.bytes==0);
    }
    for(int cut: {0,1,fsSectors/2,fsSectors-1}){
        Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(stage(i));io.failWrite=io.writes+cut;
        CHECK(!i.copyFilesystem());CHECK(i.phase()==InstallPhase::Failed);CHECK(io.untouched(p.loader));CHECK(io.untouched({p.fsTarget.end,kFlashBytes}));
        CopyProposal c{};CHECK(!i.prepareCommit(c));CHECK(c.bytes==0);
    }
    for(uint32_t addr:{p.appStage.start+5,p.appStage.start+uint32_t(app.size()),p.fsStage.start+5}){
        Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(stage(i));io.mem[addr]^=1;int before=io.writes;CHECK(!i.copyFilesystem());CHECK(io.writes==before);CHECK(io.untouched(p.fsTarget));
    }
    for(uint32_t addr:{p.appStage.start+5,p.fsStage.start+5,p.fsTarget.start+5}){
        Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(stage(i));CHECK(i.copyFilesystem());io.mem[addr]^=1;
        CopyProposal c{1,2,3};CHECK(!i.prepareCommit(c));CHECK(c.bytes==0);CHECK(io.untouched(p.loader));
    }
    for(int cut:{0,appSectors-1,appSectors+fsSectors-1}){
        Fake io(p);io.corruptWrite=cut;Installer<Fake,Sha> i(io,buf);CHECK(!stage(i));CHECK(io.untouched(p.fsTarget));
    }
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(stage(i));io.corruptWrite=io.writes+fsSectors-1;
        CHECK(!i.copyFilesystem());CopyProposal c{};CHECK(!i.prepareCommit(c));CHECK(c.bytes==0);}
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(stage(i));CHECK(i.copyFilesystem());io.failRead=io.reads;
        CopyProposal c{};CHECK(!i.prepareCommit(c));CHECK(c.bytes==0);}
    {Fake io(p);io.failRead=0;Installer<Fake,Sha> i(io,buf);CHECK(!stage(i));CHECK(io.untouched(p.fsTarget));}
    {Fake io(p);io.revoke=1;Installer<Fake,Sha> i(io,buf);CHECK(!stage(i));CHECK(io.writes==1);CHECK(io.untouched(p.fsTarget));}
    {Fake io(p);Installer<Fake,Sha> i(io,buf);CHECK(stage(i));i.abort();CHECK(!i.copyFilesystem());CHECK(io.untouched(p.fsTarget));}
    std::cout<<n<<" installer core checks passed\n";
}
