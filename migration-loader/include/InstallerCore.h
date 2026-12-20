#pragma once
#include "AdmissionPolicy.h"
#include <string.h>

namespace geekdesk_loader {
// No caller-supplied Flash addresses. A backend owns authorization and sector I/O.
inline bool sectorIn(Range r, uint32_t address) {
    return r.start <= r.end && r.end - r.start >= kSectorBytes &&
           address >= r.start && address <= r.end - kSectorBytes &&
           address % kSectorBytes == 0;
}
inline bool sameRange(Range a, Range b) { return a.start == b.start && a.end == b.end; }
inline bool installerGeometry(const DeploymentPlan& p, uint32_t appBytes) {
    return p.valid && appBytes >= 8 && appBytes <= kAppBudget &&
           p.loader.start == 0 && p.loader.end > 0 && p.loader.end <= kLoaderBudget &&
           p.loader.end % kSectorBytes == 0 && p.loader.end <= p.fsStage.start &&
           p.fsStage.start % kSectorBytes == 0 && p.fsStage.end == p.appStage.start &&
           p.appStage.start <= kFsStart && p.appStage.end == kFsStart &&
           p.appStage.start >= kFsBytes && p.fsStage.start == p.appStage.start - kFsBytes &&
           p.appStage.start == kFsStart - roundSector(appBytes) &&
           p.appStage.start >= roundSector(appBytes) &&
           sameRange(p.fsTarget, {kFsStart,kFsEnd});
}
enum class InstallPhase { Locked, Ready, AppInput, AppReady, FsInput, Staged, FsReady, CommitPrepared, Failed };
struct CopyProposal { uint32_t source, destination, bytes; };
// Caller allocates a sector buffer outside the small ESP8266 continuation stack.
struct SectorBuffer { alignas(4) uint8_t data[kSectorBytes]; };
// Backend: authorized(), writeSector(addr, buffer), read(addr, buffer, count), checkpoint().
// A successful commit only produces a proposal. It never arms RTC or restarts.
template<class Backend, class Hash> class Installer {
    Backend& io_; SectorBuffer& sector_;
    DeploymentPlan p_{}; uint32_t appBytes_ = 0, received_ = 0, used_ = 0;
    uint8_t appPin_[32]{}, fsPin_[32]{};
    InstallPhase phase_ = InstallPhase::Locked;
    bool fail() { phase_ = InstallPhase::Failed; return false; }
    bool live() { return io_.authorized() || fail(); }
    bool write(uint32_t address, Range allowed) {
        return sectorIn(allowed, address) && io_.authorized() && io_.writeSector(address, sector_.data);
    }
    bool digest(Range r, uint32_t n, const uint8_t* pin, bool requirePadding = false) {
        if (r.start > r.end || n > r.end-r.start || !io_.authorized()) return false;
        Hash h; h.reset();
        alignas(4) uint8_t b[512];
        const uint32_t total = requirePadding ? roundSector(n) : n;
        if (total > r.end-r.start) return false;
        for (uint32_t i = 0; i < total;) {
            uint32_t count = total-i < sizeof b ? total-i : sizeof b;
            if (!io_.authorized() || !io_.read(r.start+i,b,count)) return false;
            uint32_t payload = i >= n ? 0 : (n-i < count ? n-i : count);
            if (payload) h.update(b,payload);
            for (uint32_t j = payload; j < count; ++j) if (b[j] != 0xff) return false;
            i += count; io_.checkpoint();
        }
        uint8_t result[32]; h.finish(result);
        return io_.authorized() && equalBytes(result,pin,32);
    }
    bool both() { return digest(p_.appStage,appBytes_,appPin_,true) && digest(p_.fsStage,kFsBytes,fsPin_); }
public:
    Installer(Backend& io, SectorBuffer& sector):io_(io),sector_(sector) {}
    Installer(const Installer&) = delete; Installer& operator=(const Installer&) = delete;
    InstallPhase phase() const { return phase_; }
    bool begin(const Facts& f,uint32_t appBytes,const uint8_t* appPin,const uint8_t* fsPin) {
        if (phase_ != InstallPhase::Locked || !io_.authorized() || !appPin || !fsPin) return fail();
        p_ = planDeployment(f,appBytes,kFsBytes); appBytes_=appBytes;
        if (!installerGeometry(p_,appBytes_)) return fail();
        memcpy(appPin_,appPin,32); memcpy(fsPin_,fsPin,32); phase_=InstallPhase::Ready; return true;
    }
    bool startImage(bool fs) {
        if (!live() || phase_ != (fs ? InstallPhase::AppReady : InstallPhase::Ready)) return fail();
        received_=used_=0; phase_=fs?InstallPhase::FsInput:InstallPhase::AppInput; return true;
    }
    bool feed(const uint8_t* data,size_t n) {
        const bool fs=phase_==InstallPhase::FsInput;
        if (!live() || (!fs && phase_!=InstallPhase::AppInput) || !data || !n) return fail();
        const uint32_t expected=fs?kFsBytes:appBytes_; const Range r=fs?p_.fsStage:p_.appStage;
        if (received_>expected || n>expected-received_ || (!fs && received_==0 && data[0]!=0xe9)) return fail();
        while(n) {
            size_t take=kSectorBytes-used_; if(take>n)take=n;
            memcpy(sector_.data+used_,data,take); used_+=take; received_+=take; data+=take; n-=take;
            if(used_==kSectorBytes) {
                if(!write(r.start+received_-used_,r))return fail();
                used_=0; io_.checkpoint();
                if(!live())return false;
            }
        }
        return true;
    }
    bool finishImage() {
        const bool fs=phase_==InstallPhase::FsInput;
        if(!live() || (!fs && phase_!=InstallPhase::AppInput))return fail();
        const uint32_t expected=fs?kFsBytes:appBytes_; const Range r=fs?p_.fsStage:p_.appStage;
        if(received_!=expected)return fail();
        if(used_) {
            memset(sector_.data+used_,0xff,kSectorBytes-used_);
            if(!write(r.start+received_-used_,r))return fail();
            used_=0; io_.checkpoint();
                if(!live())return false;
        }
        if(!digest(r,expected,fs?fsPin_:appPin_,!fs))return fail();
        if(fs && !both())return fail();
        phase_=fs?InstallPhase::Staged:InstallPhase::AppReady; return true;
    }
    bool copyFilesystem() {
        if(!live() || phase_!=InstallPhase::Staged || !both())return fail();
        // Failure may leave the target filesystem incomplete. Running Loader is untouched.
        for(uint32_t i=0;i<kFsBytes;i+=kSectorBytes) {
            if(!io_.authorized() || !io_.read(p_.fsStage.start+i,sector_.data,kSectorBytes) ||
               !write(p_.fsTarget.start+i,p_.fsTarget))return fail();
            io_.checkpoint();
            if(!live())return false;
        }
        if(!digest(p_.fsTarget,kFsBytes,fsPin_))return fail();
        phase_=InstallPhase::FsReady; return true;
    }
    bool prepareCommit(CopyProposal& out) {
        out={0,0,0};
        if(!live() || phase_!=InstallPhase::FsReady || !both() || !digest(p_.fsTarget,kFsBytes,fsPin_))return fail();
        out={p_.appStage.start,0,appBytes_}; phase_=InstallPhase::CommitPrepared; return true;
    }
    void abort() { phase_=InstallPhase::Failed; }
};
}
