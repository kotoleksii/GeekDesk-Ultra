#include <geekdesk/WifiProvisioning.h>
#include <geekdesk/WifiJournalFs.h>
#include <cassert>
#include <cstdio>
#include <algorithm>
using namespace geekdesk::provisioning;
static unsigned checks=0;
#define CHECK(x) do{assert(x);++checks;}while(0)
struct Mock {
    uint8_t data[2][kRecordSize]{};Read state[2]={Read::Missing,Read::Missing};
    bool allow=true, failReadback=false, failAfterWrite=false;size_t limit=kRecordSize;unsigned writes=0;
    bool writable()const{return allow;}
    Read read(unsigned slot,uint8_t (&out)[kRecordSize]){if(failReadback&&writes)return Read::IoError;if(state[slot]==Read::Ok)memcpy(out,data[slot],kRecordSize);return state[slot];}
    bool write(unsigned slot,const uint8_t (&in)[kRecordSize]){++writes;memcpy(data[slot],in,limit);state[slot]=limit==kRecordSize?Read::Ok:Read::Invalid;return limit==kRecordSize&&!failAfterWrite;}
    void set(unsigned slot,const Credentials& c,uint32_t rev){assert(encode(c,rev,data[slot]));state[slot]=Read::Ok;}
};
#ifdef ARDUINO_ARCH_ESP8266
FakeLittleFS LittleFS;
#endif
int main(){
    Credentials a{},b{},got{};strcpy(a.ssid,"test-a");strcpy(a.password,"testpass1");strcpy(b.ssid,"test-b");strcpy(b.password,"testpass2");
    CHECK(valid(a)&&valid(b)&&!same(a,b)&&same(a,a));Credentials bad=a;memset(bad.password,'x',sizeof bad.password);CHECK(!valid(bad));
    uint8_t bytes[kRecordSize]{};uint32_t rev=0;CHECK(encode(a,1,bytes));CHECK(decode(bytes,got,rev)&&rev==1&&same(got,a));CHECK(!encode(a,0,bytes));
    for(size_t i=0;i<kRecordSize;++i){bytes[i]^=1;CHECK(!decode(bytes,got,rev));bytes[i]^=1;}
    // Recomputed CRC still cannot hide malformed lengths, padding, or embedded NUL.
    bytes[10]=0;put32(bytes+108,crc(bytes,108));CHECK(!decode(bytes,got,rev));CHECK(encode(a,1,bytes));bytes[107]=1;put32(bytes+108,crc(bytes,108));CHECK(!decode(bytes,got,rev));
    Mock m;Journal j;CHECK(j.load(m)==Status::Empty);CHECK(!j.credentials(got));m.allow=false;CHECK(j.commit(m,a,0)==Save::Blocked&&m.writes==0);m.allow=true;
    CHECK(j.commit(m,a,1)==Save::Conflict&&m.writes==0);CHECK(j.commit(m,a,0)==Save::Saved&&j.revision()==1);CHECK(j.credentials(got)&&same(got,a));
    CHECK(j.commit(m,a,1)==Save::Unchanged&&m.writes==1);CHECK(j.commit(m,b,1)==Save::Saved&&j.revision()==2);CHECK(j.load(m)==Status::Ready&&j.revision()==2);CHECK(j.credentials(got)&&same(got,b));
    CHECK(j.commit(m,a,1)==Save::Conflict);CHECK(j.commit(m,bad,2)==Save::Invalid);
    // Every truncated inactive-slot write must leave the previous credential selectable.
    for(size_t cut=0;cut<kRecordSize;++cut){Mock torn;torn.set(0,a,1);Journal tx;CHECK(tx.load(torn)==Status::Ready);torn.limit=cut;CHECK(tx.commit(torn,b,1)==Save::Uncertain);CHECK(tx.uncertain()&&!tx.credentials(got));CHECK(tx.commit(torn,b,1)==Save::Blocked);CHECK(tx.load(torn)==Status::Degraded&&tx.credentials(got)&&same(got,a));}
    Mock ambiguous;ambiguous.set(0,a,1);CHECK(j.load(ambiguous)==Status::Ready);ambiguous.failAfterWrite=true;CHECK(j.commit(ambiguous,b,1)==Save::Uncertain);CHECK(j.load(ambiguous)==Status::Ready&&j.revision()==2&&j.credentials(got)&&same(got,b));
    Mock io;io.set(0,a,1);CHECK(j.load(io)==Status::Ready);io.failReadback=true;CHECK(j.commit(io,b,1)==Save::Uncertain);CHECK(j.load(io)==Status::IoError);io.failReadback=false;CHECK(j.load(io)==Status::Ready&&j.revision()==2);
    Mock corrupt;corrupt.state[0]=Read::Invalid;CHECK(j.load(corrupt)==Status::Corrupt);CHECK(j.commit(corrupt,a,0)==Save::Blocked&&corrupt.writes==0);
    corrupt.set(0,a,1);corrupt.set(1,b,4);CHECK(j.load(corrupt)==Status::Corrupt);corrupt.set(0,a,2);corrupt.state[1]=Read::Missing;CHECK(j.load(corrupt)==Status::Corrupt);
    Mock full;full.set(0,a,UINT32_MAX);CHECK(j.load(full)==Status::Degraded);CHECK(j.commit(full,b,UINT32_MAX)==Save::Conflict);
    Mock p;CHECK(j.load(p)==Status::Empty);Proposal q;CHECK(q.start(a,0,100));CHECK(q.confirm(j,p,101,true)==Save::Blocked&&p.writes==0);
    CHECK(q.start(a,0,100));CHECK(!q.observe(true,false,101));CHECK(q.observe(true,true,102));CHECK(q.confirm(j,p,103,false)==Save::Blocked&&p.writes==0);
    CHECK(q.start(a,0,100));CHECK(q.observe(true,true,102));CHECK(q.confirm(j,p,102+kConfirmMs,true)==Save::Blocked&&p.writes==0);
    CHECK(q.start(a,0,100));CHECK(!q.observe(true,true,100+geekdesk::recovery::kTrialMs));CHECK(q.confirm(j,p,101,true)==Save::Blocked);
    CHECK(q.start(a,0,UINT32_MAX-10));CHECK(q.observe(true,true,5));CHECK(q.confirm(j,p,6,true)==Save::Saved);CHECK(q.confirm(j,p,7,true)==Save::Blocked);CHECK(j.credentials(got)&&same(got,a));
    CHECK(q.start(b,1,10));CHECK(q.observe(true,true,11));CHECK(q.start(a,1,12));CHECK(q.confirm(j,p,13,true)==Save::Blocked);CHECK(j.credentials(got)&&same(got,a));
    CHECK(q.start(b,1,10));CHECK(q.observe(true,true,11));CHECK(j.commit(p,b,1)==Save::Saved);CHECK(q.confirm(j,p,12,true)==Save::Conflict);
#ifdef ARDUINO_ARCH_ESP8266
    WifiJournalFs fs;CHECK(!fs.writable());CHECK(!fs.write(0,bytes));CHECK(j.load(fs)==Status::Empty);
    CHECK(encode(a,1,bytes));auto file=LittleFS.open("/gd-wifi-a.bin","w");CHECK(file.write(bytes,sizeof bytes)==sizeof bytes);file.close();CHECK(j.load(fs)==Status::Ready&&j.credentials(got)&&same(got,a));CHECK(j.commit(fs,b,1)==Save::Blocked);
    LittleFS.corrupt("/gd-wifi-a.bin",20);CHECK(j.load(fs)==Status::Corrupt);
#endif
    std::printf("Wi-Fi provisioning journal and proposal: %u/%u PASS\n",checks,checks);
}
