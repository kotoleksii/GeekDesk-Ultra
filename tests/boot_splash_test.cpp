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
    {BootSplash s;check(s.update(0,progress(false,false,false,false),none)&&s.steps()==0,"the splash is shown from power-on with no progress");
     check(s.update(100,progress(true,false,false,false),none)&&s.steps()==1,"each received item is one step");
     check(s.update(200,progress(true,true,true,false),none)&&s.steps()==3,"steps accumulate");}
    {BootSplash s;check(s.update(100,all,none),"all steps done still shows the splash at first");
     check(s.update(1499,all,none),"the splash stays at least 1.5 s");
     check(!s.update(1500,all,none)&&!s.update(1700,progress(false,false,false,false),none),"it ends after the hold once everything arrived and never returns");}
    {BootSplash s;s.update(0,progress(true,true,false,false),none);check(s.update(24999,progress(true,true,false,false),none)&&!s.update(25000,progress(true,true,false,false),none),"a missing answer cannot keep the splash longer than 25 s");}
    {BootSplash s;check(!s.update(0,progress(false,false,false,false),active),"an active alert at power-on skips the splash");check(!s.update(10,progress(false,false,false,false),none),"and the splash does not return");}
    {BootSplash s;check(!s.update(0,progress(false,false,false,false),restored),"a restored warning skips the splash");}
    {BootSplash s;s.update(0,progress(true,false,false,false),none);check(!s.update(500,progress(true,true,false,false),active),"an alert that arrives during the splash ends it at once");}
    {BootSplash s;s.update(0,none.warning?all:progress(false,false,false,false),none);s.skip();check(!s.update(10,progress(false,false,false,false),none),"skip() ends the splash for the minute of silence");}
    {BootSplash s;s.update(0,progress(true,true,true,true),none);
     check(s.linePixels(0,false)==120,"reduced motion jumps straight to the filled width");}
    {BootSplash s;s.update(0,progress(true,false,false,false),none);
     check(s.linePixels(0,true)==0,"smooth line starts empty");
     check(s.linePixels(150,true)==15&&s.linePixels(300,true)==30,"smooth line grows one step in about 300 ms");
     check(s.linePixels(900,true)==30,"smooth line stops at the target");
     s.update(1000,progress(true,true,false,false),none);check(s.linePixels(1000,true)==40&&s.linePixels(1300,true)==60,"the next step grows the same way");}
    std::cout<<checks<<" boot splash checks passed\n";
    return failures?1:0;
}
