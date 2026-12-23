#pragma once
#include <cstdint>
namespace geekdesk {
using Pixel = uint16_t;
constexpr Pixel rgb(unsigned r,unsigned g,unsigned b) { return static_cast<Pixel>(((r&248)<<8)|((g&252)<<3)|(b>>3)); }
namespace display {
// Canonical panel geometry and RGB565 semantic colors.
constexpr int width=240,height=240,center=120,inset=10,textWidth=220;
constexpr int forecastWidth=64,forecastStep=70;
// Weather hierarchy: current conditions, hourly surface, independent status footer.
// Flat editorial layout: header, hairline, hero, hairline, three hourly columns.
constexpr int flatMargin=16,flatRuleWidth=208;
constexpr int headerTextX=70,headerTextWidth=154,headerTitleBaseline=32,headerSubtitleBaseline=52,headerRuleY=68;
constexpr int weatherCityBaseline=headerTitleBaseline,weatherAlertBaseline=headerSubtitleBaseline;
constexpr int weatherAlertWidth=162,weatherTempBaseline=140,weatherConditionBaseline=176;
constexpr int weatherRangeHighBaseline=134,weatherRangeLowBaseline=152,weatherRangeRight=224,weatherRangeWidth=90;
constexpr int weatherHeroIconX=190,weatherHeroIconY=108,weatherHeroIconSide=40;
constexpr int weatherStatusStripBottom=88,weatherFreshnessBaseline=82,weatherFreshnessWidth=160,weatherFreshnessRight=224;
constexpr int weatherRuleY=186,weatherColumnWidth=70,weatherColumnFirstCenter=51,weatherColumnStep=70;
constexpr int weatherHourBaseline=210,weatherIconY=222,weatherHourlyIconSide=22,weatherHourlyTempBaseline=227;
constexpr int weatherColumnRuleTop=196,weatherColumnRuleBottom=232;
// Clock bands are disjoint: clearing one never erases another.
// Keep the date optically centered against the college mark in the shared header.
constexpr int clockDateTop=0,clockDateBottom=headerRuleY,clockDateBaseline=headerTitleBaseline,clockDateLineBaseline=headerSubtitleBaseline;
constexpr int clockDateX=headerTextX,clockDateTextWidth=headerTextWidth;
constexpr int clockDigitAdvance=50,clockColonAdvance=22,clockWidth=4*clockDigitAdvance+clockColonAdvance;
constexpr int clockLeft=(width-clockWidth)/2,clockBaseline=148,clockTop=88,clockBottom=151;
constexpr int homeLowerRuleY=170;
constexpr int clockWeatherTop=172,clockWeatherBottom=240,clockWeatherBaseline=210;
constexpr int homeAlertBarY=169,homeAlertBarHeight=3,homeAlertBarX=124,homeAlertBarWidth=100;
constexpr int alertPillX=21,alertPillY=216,alertPillWidth=198,alertPillHeight=20;
constexpr int homeCollegeMarkX=16,homeCollegeMarkY=14,homeCollegeMarkSide=40;
constexpr int homeWeatherIconX=36,homeWeatherIconY=200,homeWeatherIconSide=30;
constexpr int homeWeatherTempCenterX=84,homeWeatherTempWidth=60;
// Status column: icon and first line share a row, the second line returns to the column edge.
constexpr int homeAlertIconCenterX=139,homeAlertIconCenterY=191,homeAlertIconSide=22;
constexpr int homeAlertTitleX=154,homeAlertTitleWidth=78,homeAlertTitleBaseline=197;
constexpr int homeAlertSubtitleX=128,homeAlertSubtitleWidth=104,homeAlertSubtitleBaseline=218;
constexpr int homeStatusDividerX=120,homeStatusDividerTop=184,homeStatusDividerBottom=224;
constexpr Pixel homeStatusDivider=rgb(41,68,112),flatRule=rgb(41,68,112);
// Full-screen critical alert layout; the clock is deliberately secondary.
// Alert screen v2: Body 17 px and Title 26 px, left aligned, hairline rules.
constexpr int alertBarHeight=4,alertMarginX=16,alertRuleWidth=208,alertMarkX=16,alertMarkY=14,alertMarkSide=28;
constexpr int alertHeaderTop=14,alertHeaderHeight=28,alertHeaderBaseline=34,alertRuleY=52;
constexpr int alertTerritoryX=56,alertTerritoryWidth=112,alertTimeX=172,alertTimeWidth=52,alertTimeRight=224;
constexpr int alertIconSide=48,alertIconY=66,alertTitleX=76,alertTitleWidth=148,alertTitle1Baseline=92,alertTitle2Baseline=120;
constexpr int alertSubBaseline=150,alertSubRuleY=162,alertAction1Baseline=194,alertAction2Baseline=224;
constexpr Pixel alertHeaderText=rgb(235,235,240),alertHeaderMuted=rgb(170,170,176),alertSubText=rgb(215,205,195),alertRule=rgb(56,56,60);
constexpr int alertIconSize=48,alertIconTop=18,alertTitleBaseline=91,alertSubtitleBaseline=115;
constexpr int alertFreshnessBaseline=139,alertScopeBaseline=157,alertActionBaseline=184;
constexpr int alertTerritoryTop=193,alertTerritoryBaseline=209,alertTimeTop=215,alertTimeBaseline=232;
constexpr Pixel black=0,foreground=rgb(255,255,255),muted=rgb(161,161,166);
constexpr Pixel nightForeground=rgb(232,238,247),nightMuted=rgb(174,190,212);
constexpr Pixel critical=rgb(255,69,58),criticalOnNavy=rgb(255,105,97),caution=rgb(255,193,92);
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
constexpr Pixel collegeNavy=rgb(0,35,94),collegeGold=rgb(255,182,0);
constexpr Pixel collegeNightNavy=collegeNavy,collegeNightGold=collegeGold;
constexpr int collegeLogoCanvasSide=240,collegeLogoBadgeX=8,collegeLogoBadgeY=8,collegeLogoBadgeSide=28;
// College identity card: vector mark above the full institution name.
constexpr int collegeCardMarkSide=100,collegeCardMarkY=26,collegeCardNameWidth=216;
constexpr int collegeCardLine1=162,collegeCardLine2=186,collegeCardLine3=210;
constexpr int collegeAlertPillX=18,collegeAlertPillY=220,collegeAlertPillWidth=204,collegeAlertPillHeight=18,collegeAlertBaseline=233;
constexpr int silenceLogoSide=36,silenceLogoY=19,silenceTimeBaseline=132,silenceDividerY=150;
constexpr int silenceFirstBaseline=178,silenceSecondBaseline=199;
constexpr int silenceAlertPillX=18,silenceAlertPillY=215,silenceAlertPillWidth=204,silenceAlertPillHeight=20,silenceAlertTextCenterX=132,silenceAlertTextWidth=164;
constexpr Pixel text(bool night){return night?nightForeground:foreground;}
constexpr Pixel secondary(bool night){return night?nightMuted:muted;}
}
} // namespace geekdesk
