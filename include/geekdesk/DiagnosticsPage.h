#pragma once
#include <pgmspace.h>

namespace geekdesk {
static const char diagnosticsPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="uk"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark"><title>GeekDesk Ultra — Діагностика</title>
<style>
:root{color-scheme:light dark;--bg:#f2f2f7;--card:#fff;--fg:#1c1c1e;--muted:#6e6e73;--line:#dedee5;--blue:#007aff}
@media(prefers-color-scheme:dark){:root{--bg:#000;--card:#1c1c1e;--fg:#f5f5f7;--muted:#a1a1a6;--line:#38383a;--blue:#0a84ff}}
@media(prefers-contrast:more){:root{--muted:#505056;--line:#8e8e93}.value,#status{color:var(--fg)}}
@media(prefers-color-scheme:dark) and (prefers-contrast:more){:root{--muted:#d1d1d6;--line:#8e8e93}}
@media(forced-colors:active){section{border:1px solid CanvasText;box-shadow:none}button{border:1px solid ButtonText}}
*{box-sizing:border-box}body{margin:0;padding:32px 18px;background:var(--bg);color:var(--fg);font:16px -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;line-height:1.45}
main{max-width:720px;margin:0 auto}header{margin:4px 2px 20px}h1{font-size:28px;letter-spacing:-.7px;margin:0}header p{color:var(--muted);margin:5px 0 0}
section{background:var(--card);border-radius:16px;overflow:hidden;margin:0 0 16px;box-shadow:0 1px 2px #0000000a}h2{font-size:16px;margin:0;padding:15px 16px 8px}
.row{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:12px 16px;min-height:48px}.row+.row{border-top:1px solid var(--line)}dl{margin:0}.row dt{min-width:0}.row dd{margin:0}.value{text-align:right;font-variant-numeric:tabular-nums;color:var(--muted)}
.detail{display:block}.detail .value{display:block;text-align:left;font-size:14px;line-height:1.45;margin-top:4px;overflow-wrap:anywhere}.actions{display:flex;align-items:center;gap:12px;justify-content:flex-end;margin-top:16px}button{border:0;border-radius:10px;padding:10px 16px;min-height:44px;background:var(--blue);color:white;font:600 15px -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;cursor:pointer}button:disabled{opacity:.55}button:focus-visible{outline:3px solid var(--blue);outline-offset:3px}#status{font-size:13px;color:var(--muted)}
</style></head><body><main><header><h1>GeekDesk Ultra</h1><p>Швидкодія та мережеві затримки</p></header>
<section id="performance" aria-labelledby="performance-heading" aria-busy="false"><h2 id="performance-heading">Максимальні значення після запуску</h2>
<dl>
<div class="row"><dt>Пауза між кадрами</dt><dd class="value" id="draw">—</dd></div>
<div class="row"><dt>Цикл тривоги</dt><dd class="value" id="alertCycle">—</dd></div>
<div class="row"><dt>Цикл погоди</dt><dd class="value" id="weatherCycle">—</dd></div>
<div class="row"><dt>Обробка адмінки</dt><dd class="value" id="adminCycle">—</dd></div>
</dl></section>
<section aria-labelledby="network-heading"><h2 id="network-heading">Останні мережеві запити</h2>
<dl>
<div class="row detail"><dt>Alerts.in.ua</dt><dd class="value" id="alerts">—</dd></div>
<div class="row detail"><dt>Open-Meteo</dt><dd class="value" id="weather">—</dd></div>
</dl></section>
<div class="actions"><span id="status" role="status" aria-live="polite">Завантаження…</span><button id="refresh" type="button" aria-controls="performance">Оновити</button></div></main>
<script>
const $=id=>document.getElementById(id);
const requestTimeoutMs=8000;
function duration(ms){return Number.isFinite(ms)&&ms>=0?(ms>=1000?(ms/1000).toFixed(1)+' с':Math.round(ms)+' мс'):'—'}
function maximum(ms){return Number.isFinite(ms)&&ms>0?duration(ms):'Ще немає виміру'}
function timing(values){if(!Array.isArray(values)||values.length!==5||!values.every(Number.isFinite))return 'Ще немає виміру';const [get,body,close,total,age]=values;return 'GET '+duration(get)+' · тіло '+duration(body)+' · закриття '+duration(close)+' · разом '+duration(total)+' · '+(age<2000?'щойно':Math.floor(age/1000)+' с тому')}
async function refresh(){const button=$('refresh'),panel=$('performance'),controller=new AbortController();let timedOut=false;const timer=window.setTimeout(()=>{timedOut=true;controller.abort()},requestTimeoutMs);button.disabled=true;panel.setAttribute('aria-busy','true');$('status').textContent='Оновлення…';try{const response=await fetch('/api/status',{cache:'no-store',signal:controller.signal});if(!response.ok)throw new Error();const data=await response.json();const p=data.performance||{};$('draw').textContent=maximum(p.maxDrawGapMs);$('alertCycle').textContent=maximum(p.maxAlertCycleMs);$('weatherCycle').textContent=maximum(p.maxWeatherCycleMs);$('adminCycle').textContent=maximum(p.maxAdminCycleMs);$('alerts').textContent=timing(p.alerts);$('weather').textContent=timing(p.weather);$('status').textContent='Оновлено о '+new Date().toLocaleTimeString('uk-UA',{hour:'2-digit',minute:'2-digit',second:'2-digit'})}catch{$('status').textContent=timedOut?'Пристрій не відповідає після 8 с. Перевірте підключення.':'Не вдалося отримати стан'}finally{window.clearTimeout(timer);panel.setAttribute('aria-busy','false');button.disabled=false}}
$('refresh').addEventListener('click',refresh);refresh();
</script></body></html>)HTML";
} // namespace geekdesk
