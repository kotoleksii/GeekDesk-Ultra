#include <geekdesk/UnifiedBoot.h>
#include <geekdesk/OtaPolicy.h>
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace geekdesk;
int main(){
    unsigned checks=0;
    for(bool priv:{false,true})for(bool uni:{false,true})for(bool approved:{false,true})for(bool safe:{false,true}){
        const auto expected=!priv?(approved?unified::Mode::NormalStart:unified::Mode::Blocked):!uni?(approved?unified::Mode::Blocked:unified::Mode::Recovery):(approved&&!safe?unified::Mode::NormalStart:unified::Mode::Recovery);
        assert(unified::select(priv,uni,approved,4194304,4194304,safe)==expected);++checks;
        assert(unified::select(priv,uni,approved,2097152,4194304,safe)==unified::Mode::Blocked);++checks;
        assert(unified::select(priv,uni,approved,4194304,2097152,safe)==unified::Mode::Blocked);++checks;
    }
    for(uint32_t start:{0u,0xfffffff0u})for(uint32_t elapsed:{0u,19999u,20000u,20001u})for(bool link:{false,true})for(bool ip:{false,true}){
        auto expected=elapsed>=20000?unified::Connection::Recovery:link&&ip?unified::Connection::Normal:unified::Connection::Waiting;
        assert(unified::connection(link,ip,start+elapsed,start)==expected);++checks;
    }
    uint8_t m[ota::kManifest]={'G','D','O','1',2,1,0,0,0,0,0,2,0,0,0,8};
    assert(ota::valid(m,ota::kPrefix+8,1,2));++checks;
    assert(!ota::valid(m,ota::kPrefix+8,1,1));++checks;
    m[4]=1;assert(!ota::valid(m,ota::kPrefix+8,1,2));++checks;
    m[4]=3;assert(!ota::valid(m,ota::kPrefix+8,1,3));++checks;
    std::printf("Unified policy: %u checks passed\n",checks);
}
