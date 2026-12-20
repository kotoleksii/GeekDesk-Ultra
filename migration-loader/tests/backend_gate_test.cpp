#include "EspInstallerBackend.h"
#include <cassert>
#include <iostream>
using namespace geekdesk_loader;
FakeEsp ESP;
int main(){
    unsigned count=0;
#define CHECK(x) do{assert((x));++count;}while(0)
    Facts f{ESP.realSize,ESP.configuredSize,ESP.sketch,ESP.freeSpace,ESP.heap};
    const auto p=planDeployment(f,623520,kFsBytes);
    CHECK(p.valid);
    EspInstallerBackend io(p,623520);
    SectorBuffer b{};
    CHECK(!writeEnabled());CHECK(!io.authorized());CHECK(!io.writeSector(p.appStage.start,b.data));CHECK(ESP.writes==0);
    {
        ScopedWriteRequest scope;
#if GD_LOADER_WRITE_ENABLED == 1
        CHECK(writeEnabled());CHECK(io.authorized());
        CHECK(!io.writeSector(0,b.data));CHECK(!io.writeSector(kFsEnd,b.data));CHECK(ESP.writes==0);
        CHECK(io.writeSector(p.appStage.start,b.data));CHECK(ESP.writes==1);
        CHECK(io.read(kOldFsRange.start,b.data,512));
        ESP.mode=3;CHECK(!io.writeSector(p.fsStage.start,b.data));ESP.mode=FM_DIO;
        ESP.realSize=2097152;CHECK(!io.authorized());ESP.realSize=kFlashBytes;
        ESP.config=false;CHECK(!io.authorized());ESP.config=true;
        ESP.sketch+=4096;CHECK(!io.authorized());ESP.sketch=f.sketchBytes;
        io.restoreMode();CHECK(io.writeSector(kVendorStage,b.data));CHECK(!io.writeSector(kVendorStage-kSectorBytes,b.data));
        CHECK(!io.writeSector(kFsEnd,b.data));CHECK(ESP.erases==2&&ESP.writes==2);
#else
        CHECK(!writeEnabled());CHECK(!io.authorized());CHECK(!io.writeSector(p.appStage.start,b.data));CHECK(ESP.erases==0&&ESP.writes==0);
#endif
    }
    CHECK(!writeEnabled());CHECK(!io.authorized());CHECK(!io.writeSector(p.appStage.start,b.data));
    std::cout<<count<<" backend gate checks passed (SDK stub, profile "<<GD_LOADER_WRITE_ENABLED<<")\n";
}
