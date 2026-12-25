// Content script for TikTok: immediately locks feed during scheduled lock hours or active focus session.
(function () {
  function renderLock(remainMin, label) {
    document.querySelectorAll('video, audio').forEach((m) => {
      try { m.pause(); m.muted = true; m.src = ''; } catch (_) {}
    });
    if (document.getElementById('focus-tiktok-lock')) return;

    const h = Math.floor(remainMin / 60);
    const m = remainMin % 60;
    const remTxt = remainMin > 0 ? `Còn ${h > 0 ? `${h} giờ ` : ''}${m} phút` : 'Đang trong phiên tập trung';

    const root = document.createElement('div');
    root.id = 'focus-tiktok-lock';
    root.style.cssText = [
      'position:fixed', 'inset:0', 'z-index:2147483647',
      'background:#0E1016', 'color:#F4F6FA',
      'display:flex', 'align-items:center', 'justify-content:center',
      'font-family:"Segoe UI",system-ui,sans-serif', 'padding:24px'
    ].join(';');

    root.innerHTML = `
      <div style="max-width:460px;width:100%;background:#161922;border:1px solid rgba(232,76,92,0.5);border-radius:18px;padding:32px;text-align:center;box-shadow:0 24px 72px rgba(0,0,0,0.55);">
        <div style="display:inline-block;padding:5px 12px;border-radius:999px;background:rgba(232,76,92,0.14);color:#E84C5C;font-size:12px;font-weight:600;margin-bottom:14px;">🔒 Focus Shield • Khóa cứng</div>
        <h1 style="margin:0 0 10px;font-size:22px;font-weight:700;">TikTok đã bị khóa</h1>
        <p style="margin:0 0 18px;font-size:14px;line-height:1.6;color:#94A0B8;">${remTxt}${label ? ` (${label})` : ''}.<br>Đóng tab này và quay lại công việc nhé!</p>
      </div>`;

    document.documentElement.innerHTML = '';
    document.documentElement.appendChild(root);
  }

  function checkAndLock(policy) {
    const eff = globalThis.FocusSchedule.computeEffectivePolicy(policy || {});
    if (eff.locked) {
      renderLock(eff.remainMinutes, eff.activeLabel);
    }
  }

  chrome.storage.local.get(['focusPolicy'], (res) => checkAndLock(res.focusPolicy));
  chrome.runtime.sendMessage({ type: 'SYNC_NOW' }, (resp) => {
    if (!chrome.runtime.lastError && resp?.policy) checkAndLock(resp.policy);
  });
  chrome.storage.onChanged.addListener((changes, area) => {
    if (area === 'local' && changes.focusPolicy?.newValue) {
      checkAndLock(changes.focusPolicy.newValue);
    }
  });
})();
