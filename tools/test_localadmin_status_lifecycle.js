const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');

const html = fs.readFileSync('web/index.html', 'utf8');
function section(start, end) {
  const from = html.indexOf(start);
  const to = html.indexOf(end, from + start.length);
  assert(from >= 0 && to > from, `missing source section: ${start}`);
  return html.slice(from, to);
}

const nodes = new Map();
function element(id) {
  if (!nodes.has(id)) nodes.set(id, { textContent: '', disabled: false, setAttribute() {} });
  return nodes.get(id);
}
const requests = [];
const context = {
  AbortController,
  Date,
  Math,
  Number,
  document: { hidden: false },
  window: { setTimeout, clearTimeout },
  $: element,
  updatePerformance() {},
  alertStatusText: () => 'Тривога відсутня',
  fetch: (url, options) => new Promise((resolve, reject) => {
    const request = { url, options, resolve, reject };
    requests.push(request);
    if (requests.length > 1) options.signal.addEventListener('abort', () => {
      const error = new Error('aborted');
      error.name = 'AbortError';
      reject(error);
    }, { once: true });
  })
};
vm.createContext(context);
vm.runInContext(`
  let csrf = '', statusGeneration = 0, statusRefreshTimer = 0;
  let statusController = null, lastWarning = false;
  const requestTimeoutMs = 8000;
  ${section('async function api(', '\nfunction show(')}
  ${section('async function refreshStatus(', '\nfunction scheduleStatusRefresh(')}
  ${section('function cancelStatusRefresh(', '\nfunction fill(')}
  globalThis.refresh = refreshStatus;
  globalThis.cancel = cancelStatusRefresh;
`, context);

async function run() {
  const stale = context.refresh();
  assert.equal(requests.length, 1);
  const fresh = context.refresh();
  assert.equal(requests.length, 2);
  assert.equal(requests[0].options.signal.aborted, true, 'new status request aborts the stale one');
  const status = {
    device: 'device', firmware: 'stage', wifi: true, heap: 50000, maxBlock: 25000,
    storageRecovered: false, performance: {},
    alert: { warning: false, fresh: true, state: 'clear', level: 'unknown', retained: false }
  };
  requests[1].resolve({ ok: true, json: async () => status });
  await fresh;
  const lateStatus = { ...status, firmware: 'stale response' };
  requests[0].resolve({ ok: true, json: async () => lateStatus });
  await stale;
  assert.equal(element('firmwareVersion').textContent, 'stage', 'only current status updates the UI');
  assert.equal(element('refresh').disabled, false, 'refresh control is restored');

  const pending = context.refresh();
  assert.equal(requests.length, 3);
  context.cancel();
  assert.equal(requests[2].options.signal.aborted, true, 'hiding the page aborts its pending request');
  await pending;
  assert.equal(element('firmwareVersion').textContent, 'stage', 'cancelled status cannot overwrite the visible state');
  console.log('LocalAdmin status lifecycle: 6 scenarios passed');
}

run().catch(error => { console.error(error); process.exitCode = 1; });
