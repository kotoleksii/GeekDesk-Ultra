#pragma once
#include "InstallerCore.h"

namespace geekdesk_loader {
// Factory application is pinned to the audited vendor image. The original FS
// digest is supplied by the authenticated operator from two matching exports.
constexpr uint32_t kVendorBytes = 505200u;
constexpr uint32_t kVendorStage = kFactoryFsStart-roundSector(kVendorBytes);
constexpr Range kVendorRange{kVendorStage,kFactoryFsStart};
constexpr Range kOldFsRange{kFactoryFsStart,kFsEnd};
constexpr uint8_t kVendorPin[32]={0xa4,0x0e,0x79,0xeb,0x3f,0xf5,0x57,0xac,0xb8,0xe5,0x5c,0x71,0x14,0xfa,0xa8,0xe6,0x4c,0x82,0x97,0x40,0x30,0xa5,0x43,0x28,0xff,0xc2,0x1a,0xdb,0x75,0xc9,0xd3,0x2e};
inline bool vendorGeometry(const Facts& f){
    return flashSizeMatches(f)&&loaderWithinBudget(f)&&roundSector(f.sketchBytes)<=kVendorStage&&
        roundSector(kVendorBytes)<=kVendorStage&&kVendorStage%kSectorBytes==0;
}
template<class Backend,class Hash> bool hashRange(Backend& io, Range r,uint32_t payload,const uint8_t* pin,bool padding=false){
    if(!pin||r.start>r.end||payload>r.end-r.start||!io.authorized())return false;
    const uint32_t total=padding?roundSector(payload):payload;
    if(total>r.end-r.start)return false;
    struct ReadBuffer { alignas(4) uint8_t bytes[512]; ~ReadBuffer(){volatile uint8_t* p=bytes;for(size_t i=0;i<sizeof bytes;++i)p[i]=0;} } storage;
    auto& b=storage.bytes;Hash h;h.reset();
    for(uint32_t pos=0;pos<total;){
        uint32_t n=total-pos<sizeof b?total-pos:sizeof b;
        if(!io.authorized()||!io.read(r.start+pos,b,n))return false;
        uint32_t use=pos>=payload?0:(payload-pos<n?payload-pos:n);
        if(use)h.update(b,use);
        for(uint32_t j=use;j<n;++j)if(b[j]!=0xff)return false;
        pos+=n;io.checkpoint();
    }
    uint8_t actual[32];h.finish(actual);return io.authorized()&&equalBytes(actual,pin,32);
}
// Block transfer uses exactly one expected offset. A failed request requires
// a new session; repeating a block cannot accidentally advance the stream.
enum class SessionPhase { Idle, App, Filesystem, Staged, Prepared, RestoreApp, RestoreFs, RestoreReady, Failed };
template<class Backend,class Hash> class InstallSession {
    Backend& io_; SectorBuffer& buffer_; Installer<Backend,Hash> installer_;
    SessionPhase phase_=SessionPhase::Idle; uint32_t offset_=0, appBytes_=0;
    uint8_t backupPin_[32]{}, appPin_[32]{}, fsPin_[32]{}; CopyProposal proposal_{};
    bool restoring_=false;
    bool fail(){phase_=SessionPhase::Failed;installer_.abort();proposal_={0,0,0};return false;}
    bool live(){return io_.authorized()||fail();}
    bool writeRestore(Range r,uint32_t offset,const uint8_t* data,size_t n){
        if(!data||!n||n>kSectorBytes||offset%kSectorBytes||!sectorIn(r,r.start+offset))return fail();
        memcpy(buffer_.data,data,n);memset(buffer_.data+n,0xff,kSectorBytes-n);
        const bool ok=io_.writeSector(r.start+offset,buffer_.data);
        volatile uint8_t* wipe=buffer_.data;for(size_t i=0;i<sizeof buffer_.data;++i)wipe[i]=0;
        if(!ok)return fail();
        io_.checkpoint();return live();
    }
public:
    InstallSession(Backend& io,SectorBuffer& buf):io_(io),buffer_(buf),installer_(io,buf){}
    SessionPhase phase()const{return phase_;} uint32_t offset()const{return offset_;}
    bool begin(const Facts& facts,uint32_t appBytes,const uint8_t* appPin,const uint8_t* fsPin,const uint8_t* backupPin){
        if(phase_!=SessionPhase::Idle||!live()||!vendorGeometry(facts)||!appPin||!fsPin||!backupPin||
            !hashRange<Backend,Hash>(io_,kOldFsRange,kFactoryFsBytes,backupPin))return fail();
        memcpy(backupPin_,backupPin,32);memcpy(appPin_,appPin,32);memcpy(fsPin_,fsPin,32);appBytes_=appBytes;
        if(!installer_.begin(facts,appBytes,appPin,fsPin)||!installer_.startImage(false))return fail();
        phase_=SessionPhase::App;offset_=0;return true;
    }
    // Restore may be retried from a fresh Loader session with the private
    // verified host export. No claim of independent recovery after activation.
    bool beginRestore(const Facts& facts,const uint8_t* backupPin){
        if((phase_!=SessionPhase::Idle&&phase_!=SessionPhase::Failed)||!live()||!vendorGeometry(facts)||!backupPin)return fail();
        restoring_=true;memcpy(backupPin_,backupPin,32);phase_=SessionPhase::RestoreApp;offset_=0;return true;
    }
    bool block(uint32_t offset,const uint8_t* data,size_t n){
        if(!live()||!data||offset!=offset_)return fail();
        uint32_t total=0;
        switch(phase_){case SessionPhase::App:total=appBytes_;break;case SessionPhase::Filesystem:total=kFsBytes;break;
        case SessionPhase::RestoreApp:total=kVendorBytes;break;case SessionPhase::RestoreFs:total=kFactoryFsBytes;break;default:return fail();}
        if(offset_>=total||n!=(total-offset_<kSectorBytes?total-offset_:kSectorBytes))return fail();
        if(phase_==SessionPhase::App||phase_==SessionPhase::Filesystem){
            if(!installer_.feed(data,n))return fail();
        }else if(phase_==SessionPhase::RestoreApp){
            if(!offset_&&data[0]!=0xe9)return fail();
            if(!writeRestore(kVendorRange,offset_,data,n))return false;
        }else if(!writeRestore(kOldFsRange,offset_,data,n))return false;
        offset_+=n;if(offset_!=total)return true;
        if(phase_==SessionPhase::App){if(!installer_.finishImage()||!installer_.startImage(true))return fail();phase_=SessionPhase::Filesystem;offset_=0;}
        else if(phase_==SessionPhase::Filesystem){if(!installer_.finishImage())return fail();phase_=SessionPhase::Staged;}
        else if(phase_==SessionPhase::RestoreApp){if(!hashRange<Backend,Hash>(io_,kVendorRange,kVendorBytes,kVendorPin,true))return fail();phase_=SessionPhase::RestoreFs;offset_=0;}
        else {if(!hashRange<Backend,Hash>(io_,kOldFsRange,kFactoryFsBytes,backupPin_))return fail();phase_=SessionPhase::RestoreReady;}
        return true;
    }
    bool prepare(){
        if(!live())return false;
        if(phase_==SessionPhase::Staged){if(!installer_.copyFilesystem()||!installer_.prepareCommit(proposal_))return fail();}
        else if(phase_==SessionPhase::RestoreReady){
            if(!hashRange<Backend,Hash>(io_,kVendorRange,kVendorBytes,kVendorPin,true)||!hashRange<Backend,Hash>(io_,kOldFsRange,kFactoryFsBytes,backupPin_))return fail();
            proposal_={kVendorStage,0,kVendorBytes};
        }else return fail();
        phase_=SessionPhase::Prepared;return true;
    }
    bool proposal(CopyProposal& out)const{out={0,0,0};if(phase_!=SessionPhase::Prepared||!io_.authorized())return false;out=proposal_;return true;}
    bool verifyPrepared(CopyProposal& out){
        if(!proposal(out))return fail();
        const bool valid=restoring_?
            hashRange<Backend,Hash>(io_,kVendorRange,kVendorBytes,kVendorPin,true)&&hashRange<Backend,Hash>(io_,kOldFsRange,kFactoryFsBytes,backupPin_):
            hashRange<Backend,Hash>(io_,{proposal_.source,kFsStart},appBytes_,appPin_,true)&&hashRange<Backend,Hash>(io_,{kFsStart,kFsEnd},kFsBytes,fsPin_);
        if(!valid){out={0,0,0};return fail();}return true;
    }
    void abort(){fail();}
};
}
