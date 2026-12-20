#include "InstallSession.h"
#include <openssl/evp.h>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
using namespace geekdesk_loader;
struct Sha { EVP_MD_CTX* c=EVP_MD_CTX_new(); ~Sha(){EVP_MD_CTX_free(c);} void reset(){assert(EVP_DigestInit_ex(c,EVP_sha256(),nullptr));} void update(const uint8_t*p,size_t n){assert(EVP_DigestUpdate(c,p,n));}void finish(uint8_t*p){unsigned n;assert(EVP_DigestFinal_ex(c,p,&n)&&n==32);} };
struct Io {std::vector<uint8_t> mem=std::vector<uint8_t>(kFlashBytes,0x5a);bool allow=true;int writes=0,failAt=-1; bool authorized()const{return allow;}
 bool read(uint32_t a,uint8_t*d,size_t n){if(!allow||a>mem.size()||n>mem.size()-a)return false;memcpy(d,mem.data()+a,n);return true;}
 bool writeSector(uint32_t a,const uint8_t*d){assert(a>=kVendorStage&&a+kSectorBytes<=kFsEnd&&a%kSectorBytes==0);if(writes++==failAt)return false;memcpy(mem.data()+a,d,kSectorBytes);return true;} void checkpoint(){} };
void pin(const uint8_t*p,size_t n,uint8_t*out){Sha h;h.reset();h.update(p,n);h.finish(out);}
int main(int argc,char**argv){unsigned count=0;
#define CHECK(x) do{assert((x));++count;}while(0)
 Facts f{kFlashBytes,kFlashBytes,284192,kFsStart-roundSector(284192),20000};SectorBuffer b;
 std::vector<uint8_t> app(623504,0x11),fs(kFsBytes,0x22),old(kFactoryFsBytes,0x5a);app[0]=0xe9;
 uint8_t ap[32],fp[32],bp[32];pin(app.data(),app.size(),ap);pin(fs.data(),fs.size(),fp);pin(old.data(),old.size(),bp);
 auto send=[](InstallSession<Io,Sha>&s,const std::vector<uint8_t>&v){for(uint32_t i=0;i<v.size();i+=kSectorBytes){size_t n=v.size()-i<kSectorBytes?v.size()-i:kSectorBytes;if(!s.block(i,v.data()+i,n))return false;}return true;};
 {Io io;InstallSession<Io,Sha>s(io,b);CopyProposal p{};CHECK(!s.proposal(p));CHECK(s.begin(f,app.size(),ap,fp,bp));CHECK(io.writes==0);CHECK(send(s,app));CHECK(s.phase()==SessionPhase::Filesystem);CHECK(send(s,fs));CHECK(s.phase()==SessionPhase::Staged);CHECK(!s.proposal(p));CHECK(s.prepare());CHECK(s.verifyPrepared(p));CHECK(p.source==kFsStart-roundSector(app.size())&&p.destination==0&&p.bytes==app.size());CHECK(!memcmp(io.mem.data()+kFsStart,fs.data(),fs.size()));CHECK(io.mem[0]==0x5a&&io.mem[kFsEnd]==0x5a);}
 {Io io;io.mem[kFactoryFsStart]^=1;InstallSession<Io,Sha>s(io,b);CHECK(!s.begin(f,app.size(),ap,fp,bp));CHECK(io.writes==0);}
 {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.begin(f,app.size(),ap,fp,bp));CHECK(!s.block(4096,app.data(),4096));CHECK(io.writes==0);}
 {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.begin(f,app.size(),ap,fp,bp));CHECK(s.block(0,app.data(),4096));CHECK(!s.block(0,app.data(),4096));CHECK(io.writes==1);}
 {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.begin(f,app.size(),ap,fp,bp));CHECK(!s.block(0,app.data(),4095));CHECK(io.writes==0);}
 {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.begin(f,app.size(),ap,fp,bp));io.failAt=0;CHECK(!send(s,app));CHECK(!s.prepare());}
 {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.begin(f,app.size(),ap,fp,bp));CHECK(send(s,app));CHECK(send(s,fs));io.mem[kFsStart-roundSector(app.size())]^=1;CHECK(!s.prepare());}
 {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.beginRestore(f,bp));std::vector<uint8_t>wrong(kVendorBytes,0xe9);CHECK(!send(s,wrong));CHECK(s.phase()==SessionPhase::Failed);CHECK(io.mem[kFactoryFsStart]==0x5a);}
 {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.begin(f,app.size(),ap,fp,bp));CHECK(send(s,app));CHECK(send(s,fs));CHECK(s.prepare());io.mem[kFsStart]^=1;CopyProposal p{};CHECK(!s.verifyPrepared(p));CHECK(p.bytes==0);}
 if(argc==2){std::ifstream in(argv[1],std::ios::binary);std::vector<uint8_t>vendor((std::istreambuf_iterator<char>(in)),{});CHECK(vendor.size()==kVendorBytes);
  {Io io;memset(io.mem.data()+kFactoryFsStart,0x22,kFactoryFsBytes);InstallSession<Io,Sha>s(io,b);CHECK(s.beginRestore(f,bp));CHECK(send(s,vendor));CHECK(s.phase()==SessionPhase::RestoreFs);CHECK(send(s,old));CHECK(s.prepare());CopyProposal p{};CHECK(s.verifyPrepared(p));CHECK(p.source==kVendorStage&&p.bytes==kVendorBytes&&p.destination==0);CHECK(!memcmp(io.mem.data()+kFactoryFsStart,old.data(),old.size()));CHECK(io.mem[0]==0x5a&&io.mem[kFsEnd]==0x5a);}
  {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.begin(f,app.size(),ap,fp,bp));CHECK(send(s,app));s.abort();CHECK(s.beginRestore(f,bp));CHECK(send(s,vendor));CHECK(send(s,old));CHECK(s.prepare());CopyProposal p{};CHECK(s.verifyPrepared(p));}
  {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.beginRestore(f,bp));CHECK(send(s,vendor));io.failAt=io.writes+3;CHECK(!send(s,old));CHECK(!s.prepare());}
  {Io io;InstallSession<Io,Sha>s(io,b);CHECK(s.beginRestore(f,bp));CHECK(send(s,vendor));old[0]^=1;CHECK(!send(s,old));old[0]^=1;CHECK(!s.prepare());}
 }
 std::cout<<count<<" installation session checks passed\n";
}
