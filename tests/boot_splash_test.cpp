#include "geekdesk/BootSplash.h"
#include <iostream>
using namespace geekdesk;
static int checks=0,failures=0;
static void check(bool ok,const char* label){++checks;if(!ok){++failures;std::cout<<"FAIL: "<<label<<"\n";}else std::cout<<"PASS: "<<label<<"\n";}
static BootProgress progress(bool wifi,bool time,bool alerts,bool weather){BootProgress p;p.wifi=wifi;p.time=time;p.alerts=alerts;p.weather=weather;return p;}
int main(){
    const View none(State::Unknown,false,false,false);
    const View active(State::Active,true,true,true,State::Active,ThreatLevel::Red);
    const View restored(State::Unknown,false,true,true,State::Active,ThreatLevel::Red);
    const BootProgress all=progress(true,true,true,true);
    {BootSplash s;check(s.update(0,progress(false,false,false,false),none),"the splash is shown from power-on with no progress");
     check(s.update(200,progress(true,true,true,false),none),"it stays while any of the four items is missing");}
    {BootSplash s;check(s.update(100,all,none),"all steps done still shows the splash at first");
     check(s.update(1499,all,none),"the splash stays at least 1.5 s");
     check(!s.update(1500,all,none)&&!s.update(1700,progress(false,false,false,false),none),"it ends after the hold once everything arrived and never returns");}
    {BootSplash s;s.update(0,progress(true,true,false,false),none);check(s.update(24999,progress(true,true,false,false),none)&&!s.update(25000,progress(true,true,false,false),none),"a missing answer cannot keep the splash longer than 25 s");}
    {BootSplash s;const BootProgress none4=progress(false,false,false,false);
     check(s.update(0,none4,active)&&s.update(7999,none4,active),"a standing alert does not cut the splash short");
     check(!s.update(8000,none4,active)&&!s.update(8100,none4,none),"it yields to the alert after 8 s and never returns");}
    {BootSplash s;const BootProgress none4=progress(false,false,false,false);
     check(s.update(7999,none4,restored)&&!s.update(8000,none4,restored),"a restored warning is shown after the same grace");}
    {BootSplash s;check(s.update(100,all,active),"with an alert the splash still plays");check(!s.update(2100,all,active),"and ends normally once everything arrived");}
    {BootSplash s;s.update(0,progress(false,false,false,false),none);s.skip();check(!s.update(10,progress(false,false,false,false),none),"skip() ends the splash for the minute of silence");}
    std::cout<<checks<<" boot splash checks passed\n";
    return failures?1:0;
}
