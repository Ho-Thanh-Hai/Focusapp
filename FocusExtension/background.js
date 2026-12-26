// Background service worker: syncs Focus Pro policy every 1.5s & falls back to cached schedule offline.
importScripts('schedule_logic.js');

const BRIDGE_URL = 'http://127.0.0.1:38471/heartbeat';
const POLL_MS = 1500;
const DEFAULT_POLICY = {
  locked: false,
  inSchedule: false,
  isFocusing: false,
  remainMin: 0,
  techSafe: false,
  emergencyOverride: false,
  schedules: [],
  blacklist: [],
  whitelist: [],
  lastSyncTs: 0,
  online: false
};

let latestVisibleYtTitle = '';
let latestVisibleTs = 0;

function detectBrowserName() {
  const ua = navigator.userAgent || '';
  if (ua.includes('coc_coc_browser')) return 'Coc Coc';
  if (ua.includes('Edg/')) return 'Edge';
  return 'Chrome';
}

async function syncOnce(extraEvent = null) {
  const stored = await chrome.storage.local.get(['focusPolicy', 'workProfile']);
  let cached = stored.focusPolicy || { ...DEFAULT_POLICY };

  const payload = {
    browser: detectBrowserName(),
    workProfile: Boolean(stored.workProfile),
    visibleTitle: (Date.now() - latestVisibleTs < 5000) ? latestVisibleYtTitle : ''
  };
  if (extraEvent) {
    payload.event = extraEvent.event || '';
    payload.videoTitle = extraEvent.videoTitle || '';
    payload.reason = extraEvent.reason || '';
  }

  try {
    const ctrl = new AbortController();
    const timer = setTimeout(() => ctrl.abort(), 900);
    const resp = await fetch(BRIDGE_URL, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(payload),
      signal: ctrl.signal
    });
    clearTimeout(timer);

    if (resp.ok) {
      const data = await resp.json();
      cached = {
        ...cached,
        ...data,
        lastSyncTs: Date.now(),
        online: true
      };
      await chrome.storage.local.set({ focusPolicy: cached });
      return cached;
    }
  } catch (_) {
    // Focus Pro unreachable -> keep cached schedules enforced locally!
    cached = { ...cached, online: false };
    await chrome.storage.local.set({ focusPolicy: cached });
  }
  return cached;
}

chrome.runtime.onMessage.addListener((msg, _sender, sendResponse) => {
  if (!msg || typeof msg !== 'object') return false;

  if (msg.type === 'REPORT_YT_TITLE' || msg.type === 'REPORT_SOCIAL_TITLE') {
    if (msg.title) {
      latestVisibleYtTitle = String(msg.title);
      latestVisibleTs = Date.now();
    }
    syncOnce().then((policy) => sendResponse({ ok: true, policy }));
    return true;
  }

  if (msg.type === 'SET_WORK_PROFILE') {
    chrome.storage.local.get(['focusPolicy']).then(async (res) => {
      const policy = res.focusPolicy || DEFAULT_POLICY;
      const eff = globalThis.FocusSchedule.computeEffectivePolicy(policy);
      if (eff.locked) {
        sendResponse({ ok: false, error: 'Chỉ đổi được Profile Công Việc khi ở ngoài Giờ Khóa.' });
        return;
      }
      const next = Boolean(msg.enabled);
      await chrome.storage.local.set({ workProfile: next });
      await syncOnce();
      sendResponse({ ok: true, workProfile: next });
    });
    return true;
  }

  if (msg.type === 'SYNC_NOW') {
    syncOnce().then((policy) => sendResponse({ ok: true, policy }));
    return true;
  }

  if (msg.type === 'LOG_EVENT') {
    syncOnce({
      event: msg.event,
      videoTitle: msg.videoTitle,
      reason: msg.reason
    }).then(() => sendResponse({ ok: true }));
    return true;
  }

  if (msg.type === 'GET_STATUS') {
    chrome.storage.local.get(['focusPolicy', 'ytIntent', 'workProfile']).then((res) => {
      const policy = res.focusPolicy || DEFAULT_POLICY;
      const effective = globalThis.FocusSchedule.computeEffectivePolicy(policy);
      sendResponse({ policy, effective, ytIntent: res.ytIntent || null, workProfile: Boolean(res.workProfile) });
    });
    return true;
  }

  return false;
});

chrome.alarms.create('focus-shield-sync', { periodInMinutes: 0.5 });
chrome.alarms.onAlarm.addListener((alarm) => {
  if (alarm.name === 'focus-shield-sync') syncOnce();
});
chrome.runtime.onStartup.addListener(() => syncOnce());
chrome.runtime.onInstalled.addListener(() => syncOnce());

syncOnce();
setInterval(() => { syncOnce(); }, POLL_MS);
