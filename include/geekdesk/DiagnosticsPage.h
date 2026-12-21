#pragma once
#include <pgmspace.h>

namespace geekdesk {
static const char diagnosticsPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="uk"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark"><title>GeekDesk Ultra — Діагностика</title>
<style>
:root{color-scheme:light dark;--bg:#f2f2f7;--card:#fff;--fg:#1c1c1e;--muted:#6e6e73;--line:#dedee5;--blue:#007aff}
*{box-sizing:border-box}body{margin:0;padding:32px 18px;background:var(--bg);color:var(--fg);font:15px -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;line-height:1.45}
main{max-width:720px;margin:0 auto}header{margin:4px 2px 20px}h1{font-size:28px;letter-spacing:-.7px;margin:0}header p{color:var(--muted);margin:5px 0 0}
section{background:var(--card);border-radius:16px;overflow:hidden;margin:0 0 16px;box-shadow:0 1px 2px #0000000a}h2{font-size:16px;margin:0;padding:15px 16px 8px}
.row{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:12px 16px;min-height:48px}.row+.row{border-top:1px solid var(--line)}.value{text-align:right;font-variant-numeric:tabular-nums;color:var(--muted)}
.detail{display:block}.detail .value{display:block;text-align:left;font-size:13px;line-height:1.45;margin-top:4px;overflow-wrap:anywhere}.actions{display:flex;align-items:center;gap:12px;justify-content:flex-end;margin-top:16px}button{border:0;border-radius:10px;padding:10px 16px;min-height:42px;background:var(--blue);color:white;font:600 15px -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;cursor:pointer}button:disabled{opacity:.55}button:focus-visible{outline:3px solid var(--blue);outline-offset:3px}#status{font-size:13px;color:var(--muted)}
</style></head><body><main><header><h1>GeekDesk Ultra</h1><p>Швидкодія та мережеві затримки</p></header>
<section><h2>Максимальні значення після запуску</h2>
<div class="row"><span>Пауза між кадрами</span><span class="value" id="draw">—</span></div>
<div class="row"><span>Цикл тривоги</span><span class="value" id="alertCycle">—</span></div>
<div class="row"><span>Цикл погоди</span><span class="value" id="weatherCycle">—</span></div>
<div class="row"><span>Обробка адмінки</span><span class="value" id="adminCycle">—</span></div></section>
<section><h2>Останні мережеві запити</h2>
<div class="row detail"><span>Alerts.in.ua</span><span class="value" id="alerts">—</span></div>
<div class="row detail"><span>Open-Meteo</span><span class="value" id="weather">—</span></div></section>
<div class="actions"><span id="status" role="status">Завантаження…</span><button id="refresh" type="button">Оновити</button></div></main>
<script>
const $=id=>document.getElementById(id);
function duration(ms){return Number.isFinite(ms)&&ms>=0?(ms>=1000?(ms/1000).toFixed(1)+' с':Math.round(ms)+' мс'):'—'}
function maximum(ms){return Number.isFinite(ms)&&ms>0?duration(ms):'Ще немає виміру'}
function timing(values){if(!Array.isArray(values)||values.length!==5||!values.every(Number.isFinite))return 'Ще немає виміру';const [get,body,close,total,age]=values;return 'GET '+duration(get)+' · тіло '+duration(body)+' · закриття '+duration(close)+' · разом '+duration(total)+' · '+(age<2000?'щойно':Math.floor(age/1000)+' с тому')}
async function refresh(){const button=$('refresh');button.disabled=true;$('status').textContent='Оновлення…';try{const response=await fetch('/api/status',{cache:'no-store'});if(!response.ok)throw new Error();const data=await response.json();const p=data.performance||{};$('draw').textContent=maximum(p.maxDrawGapMs);$('alertCycle').textContent=maximum(p.maxAlertCycleMs);$('weatherCycle').textContent=maximum(p.maxWeatherCycleMs);$('adminCycle').textContent=maximum(p.maxAdminCycleMs);$('alerts').textContent=timing(p.alerts);$('weather').textContent=timing(p.weather);$('status').textContent='Оновлено о '+new Date().toLocaleTimeString('uk-UA',{hour:'2-digit',minute:'2-digit',second:'2-digit'})}catch{$('status').textContent='Не вдалося отримати стан'}finally{button.disabled=false}}
$('refresh').addEventListener('click',refresh);refresh();
</script></body></html>)HTML";
} // namespace geekdesk
