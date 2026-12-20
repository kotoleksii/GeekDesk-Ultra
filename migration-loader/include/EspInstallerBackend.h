#pragma once
#include <Arduino.h>
#include <flash_hal.h>
#include "InstallSession.h"

#if !defined(GD_LOADER_WRITE_ENABLED) || (GD_LOADER_WRITE_ENABLED != 0 && GD_LOADER_WRITE_ENABLED != 1)
#error "Explicit Loader build policy required"
#endif
#if GD_LOADER_WRITE_ENABLED == 1 && (!defined(GD_LOADER_FIRST_INSTALL) || GD_LOADER_FIRST_INSTALL != 1)
#error "Write-capable builds require the private first-install profile"
#endif
namespace geekdesk_loader {
// The private profile grants I/O only within one authenticated session request.
// The public build is permanently locked; no persistent or HTTP flag setter.
inline bool& requestWriteScope(){static bool active=false;return active;}
class ScopedWriteRequest {
public:
    ScopedWriteRequest(){requestWriteScope()=GD_LOADER_WRITE_ENABLED==1;}
    ~ScopedWriteRequest(){requestWriteScope()=false;}
    ScopedWriteRequest(const ScopedWriteRequest&)=delete;
    ScopedWriteRequest& operator=(const ScopedWriteRequest&)=delete;
};
inline bool writeEnabled(){static const volatile uint8_t gate=GD_LOADER_WRITE_ENABLED;return gate==1&&requestWriteScope();}
inline bool linkerMatches() {
    return FS_PHYS_ADDR == kFsStart && FS_PHYS_SIZE == kFsBytes &&
           uint32_t(EEPROM_start)-0x40200000u == kEepromStart &&
           FS_PHYS_PAGE == 256u && FS_PHYS_BLOCK == 8192u;
}
// SDK I/O requires a scoped, authenticated request and rechecked geometry.
class EspInstallerBackend {
    DeploymentPlan plan_;
    uint32_t appBytes_;
    bool restore_=false;
public:
    EspInstallerBackend(DeploymentPlan plan,uint32_t bytes):plan_(plan),appBytes_(bytes) {}
    void restoreMode(){restore_=true;}
    bool authorized() const {
        if (!writeEnabled() || !installerGeometry(plan_,appBytes_) || !linkerMatches() ||
            !ESP.checkFlashConfig(true) || ESP.getFlashChipMode()!=FM_DIO) return false;
        const Facts facts{ESP.getFlashChipRealSize(),ESP.getFlashChipSize(),ESP.getSketchSize(),
                          ESP.getFreeSketchSpace(),ESP.getFreeHeap()};
        const auto current=planDeployment(facts,appBytes_,kFsBytes);
        return current.valid && sameRange(current.loader,plan_.loader) &&
               sameRange(current.appStage,plan_.appStage) && sameRange(current.fsStage,plan_.fsStage) &&
               sameRange(current.fsTarget,plan_.fsTarget);
    }
    bool writeSector(uint32_t address,const uint8_t* data) {
        if(!authorized() || !data || reinterpret_cast<uintptr_t>(data)%4 ||
           !(restore_?(sectorIn(kVendorRange,address)||sectorIn(kOldFsRange,address)):
             (sectorIn(plan_.appStage,address)||sectorIn(plan_.fsStage,address)||sectorIn(plan_.fsTarget,address))))return false;
        return ESP.flashEraseSector(address/kSectorBytes) &&
               ESP.flashWrite(address,reinterpret_cast<const uint32_t*>(data),kSectorBytes);
    }
    bool read(uint32_t address,uint8_t* data,size_t n) {
        if(!authorized() || !data || !n || n>kSectorBytes || address%4 || n%4 || reinterpret_cast<uintptr_t>(data)%4)return false;
        const Range ranges[]={plan_.appStage,plan_.fsStage,plan_.fsTarget,kOldFsRange,kVendorRange};
        for(const auto& r:ranges)if(r.start<=address && address<=r.end && n<=r.end-address)
            return ESP.flashRead(address,reinterpret_cast<uint32_t*>(data),n);
        return false;
    }
    void checkpoint(){ delay(0); }
};
}
