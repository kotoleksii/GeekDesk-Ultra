#pragma once
#include <cstdint>
namespace geekdesk {
using Pixel = uint16_t;
constexpr Pixel rgb(unsigned r,unsigned g,unsigned b) { return static_cast<Pixel>(((r&248)<<8)|((g&252)<<3)|(b>>3)); }
namespace display {
// Canonical panel geometry and RGB565 semantic colors.
constexpr int width=240,height=240,center=120,inset=10,textWidth=220;
constexpr int forecastWidth=43,forecastStep=45;
// Weather hierarchy: current conditions, hourly surface, independent status footer.
constexpr int weatherCityBaseline=22,weatherTempBaseline=122,weatherConditionBaseline=139;
constexpr int weatherRangeBaseline=155;
constexpr int weatherHeroIconX=120,weatherHeroIconY=50,weatherHeroIconSide=40;
constexpr int weatherHourBaseline=171,weatherIconY=183,weatherHourlyIconSide=20,weatherHourlyTempBaseline=205;
constexpr int weatherFooterTop=208,weatherFreshnessBaseline=221,weatherAlertBaseline=236;
constexpr int weatherFreshnessCenterX=120,weatherFreshnessWidth=180,weatherAlertCenterX=120,weatherAlertWidth=208;
// Clock bands are disjoint: clearing one never erases another.
// Keep the date optically centered against the college mark in the shared header.
constexpr int clockDateTop=0,clockDateBottom=51,clockDateBaseline=30;
constexpr int clockDateCenterX=138,clockDateTextWidth=184;
constexpr int clockDigitAdvance=50,clockColonAdvance=22,clockWidth=4*clockDigitAdvance+clockColonAdvance;
constexpr int clockLeft=(width-clockWidth)/2,clockBaseline=138,clockTop=78,clockBottom=141;
constexpr int clockWeatherTop=153,clockWeatherBottom=214,clockWeatherBaseline=188,clockWeatherIconY=181;
constexpr int clockWeatherFreshnessBaseline=205,clockStatusTop=214,clockStatusBaseline=231;
constexpr int alertPillX=21,alertPillY=216,alertPillWidth=198,alertPillHeight=20;
constexpr int homeCollegeMarkX=8,homeCollegeMarkY=8,homeCollegeMarkSide=28;
constexpr int homeWeatherIconX=43,homeWeatherIconY=181,homeWeatherIconSide=30;
constexpr int homeWeatherTempCenterX=82,homeWeatherTempWidth=62;
constexpr int homeAlertIconCenterX=136,homeAlertIconCenterY=181,homeAlertIconSide=26;
constexpr int homeAlertTextCenterX=194,homeAlertTextWidth=88;
constexpr int homeAlertTitleBaseline=178,homeAlertSubtitleBaseline=195;
constexpr int homeStatusDividerX=120,homeStatusDividerTop=164,homeStatusDividerBottom=202;
constexpr Pixel homeStatusDivider=rgb(41,68,112);
// Full-screen critical alert layout; the clock is deliberately secondary.
constexpr int alertIconSize=48,alertIconTop=18,alertTitleBaseline=91,alertSubtitleBaseline=115;
constexpr int alertFreshnessBaseline=139,alertScopeBaseline=157,alertActionBaseline=184;
constexpr int alertTerritoryTop=193,alertTerritoryBaseline=209,alertTimeTop=215,alertTimeBaseline=232;
constexpr Pixel black=0,foreground=rgb(255,255,255),muted=rgb(161,161,166);
constexpr Pixel nightForeground=rgb(232,238,247),nightMuted=rgb(174,190,212);
constexpr Pixel critical=rgb(255,69,58),caution=rgb(255,193,92);
constexpr Pixel safeGreen=rgb(48,209,88);
constexpr Pixel alertPill=rgb(49,19,24),alertPillNight=rgb(35,16,20);
constexpr Pixel alertPillYellow=rgb(48,40,14),alertPillYellowNight=rgb(35,29,12);
constexpr Pixel alertPillCaution=rgb(43,31,16),alertPillCautionNight=rgb(32,25,15);
constexpr Pixel alertPillUnknown=rgb(35,38,45),alertPillUnknownNight=rgb(26,28,34);
constexpr Pixel threatYellow=rgb(255,214,10);
constexpr Pixel sun=rgb(255,214,10),cloud=rgb(232,239,247),rain=rgb(109,198,255);
constexpr Pixel weatherMuted=rgb(216,234,250),precipitation=rgb(139,213,255);
constexpr Pixel nightCard=rgb(29,10,13),dayCard=rgb(27,63,105),darkCard=rgb(25,38,59);
constexpr Pixel faceCard=rgb(33,32,33),faceWeatherCard=rgb(25,59,99),faceTick=rgb(99,99,102);
constexpr int faceWeatherIconSide=24;
constexpr int faceFooterTop=214,faceFooterBaseline=231,analogCenterY=105;
constexpr Pixel weatherFooter=rgb(12,26,44);
constexpr Pixel collegeNavy=rgb(0,35,94),collegeGold=rgb(255,182,0);
constexpr Pixel collegeNightNavy=collegeNavy,collegeNightGold=collegeGold;
constexpr int collegeLogoCanvasSide=240,collegeLogoBadgeX=8,collegeLogoBadgeY=8,collegeLogoBadgeSide=28;
constexpr int collegeAlertPillX=18,collegeAlertPillY=220,collegeAlertPillWidth=204,collegeAlertPillHeight=18,collegeAlertBaseline=233;
constexpr int silenceLogoSide=36,silenceLogoY=19,silenceTimeBaseline=132,silenceDividerY=150;
constexpr int silenceFirstBaseline=178,silenceSecondBaseline=199;
constexpr int silenceAlertPillX=18,silenceAlertPillY=215,silenceAlertPillWidth=204,silenceAlertPillHeight=20,silenceAlertTextCenterX=132,silenceAlertTextWidth=164;
constexpr Pixel text(bool night){return night?nightForeground:foreground;}
constexpr Pixel secondary(bool night){return night?nightMuted:muted;}
}
} // namespace geekdesk
