// Content script for TikTok & Facebook: locks completely on Personal profile; allows Studio/Business & short-gated links on Work profile.
(function () {
  let currentPolicy = { locked: false, schedules: [], lastSyncTs: 0, online: false };
  let isWorkProfile = false;
  let socialIntent = null; // { purpose, expiresAt, platform }
  let activeOverlayKind = '';
  let lastUrl = location.href;

  function escapeHtml(s) {
    return String(s || '').replace(/[&<>"']/g, (c) => ({
      '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
    }[c]));
  }

  function pauseAllMedia() {
    document.querySelectorAll('video, audio').forEach((m) => {
      try { m.pause(); m.muted = true; } catch (_) {}
    });
  }

  function unmuteMedia() {
    document.querySelectorAll('video, audio').forEach((m) => {
      try { m.muted = false; } catch (_) {}
    });
  }

  function removeOverlay() {
    const el = document.getElementById('focus-social-overlay');
    if (el) el.remove();
    activeOverlayKind = '';
  }

  function ensurePill() {
    let pill = document.getElementById('focus-social-pill');
    const eff = globalThis.FocusSchedule.computeEffectivePolicy(currentPolicy);
    if (!eff.locked || !isWorkProfile || !socialIntent || socialIntent.expiresAt <= Date.now()) {
      if (pill) pill.remove();
      return;
    }
    if (!document.body) return;
    if (!pill) {
      pill = document.createElement('div');
      pill.id = 'focus-social-pill';
      pill.style.cssText = 'position:fixed;right:18px;bottom:18px;z-index:2147483635;background:rgba(22,25,34,0.92);border:1px solid #282F42;border-radius:999px;padding:7px 14px;color:#F4F6FA;font-family:"Segoe UI",system-ui,sans-serif;font-size:12.5px;font-weight:600;display:flex;align-items:center;gap:8px;box-shadow:0 8px 24px rgba(0,0,0,0.35);';
      document.body.appendChild(pill);
    }
    const remSec = Math.max(0, Math.floor((socialIntent.expiresAt - Date.now()) / 1000));
    const mm = String(Math.floor(remSec / 60)).padStart(2, '0');
    const ss = String(remSec % 60).padStart(2, '0');
    pill.innerHTML = `<span style="width:8px;height:8px;border-radius:50%;background:#18B87E;"></span><span>💼 ${escapeHtml(socialIntent.purpose.slice(0, 22))}</span><span>·</span><span>${mm}:${ss}</span>`;
  }

  function showHardBlock(verdict, eff) {
    pauseAllMedia();
    if (activeOverlayKind === 'hard:' + verdict.platform) return;
    removeOverlay();
    activeOverlayKind = 'hard:' + verdict.platform;

    const h = Math.floor((eff.remainMinutes || 0) / 60);
    const m = (eff.remainMinutes || 0) % 60;
    const remTxt = eff.remainMinutes > 0 ? `Còn ${h > 0 ? `${h} giờ ` : ''}${m} phút` : 'Đang trong phiên tập trung';
    const platName = verdict.platform === 'facebook' ? 'Facebook' : 'TikTok';
    const studioBtnLabel = verdict.platform === 'facebook' ? '↗ Mở Meta Business Suite' : '↗ Mở TikTok Studio';
    const studioBtn = verdict.studioUrl
      ? `<a href="${escapeHtml(verdict.studioUrl)}" style="display:block;width:100%;box-sizing:border-box;padding:11px 16px;border-radius:11px;background:#4F8BFF;color:#FFFFFF;font-size:14px;font-weight:600;text-decoration:none;margin-top:16px;">${studioBtnLabel}</a>`
      : '';

    const ov = document.createElement('div');
    ov.id = 'focus-social-overlay';
    ov.style.cssText = 'position:fixed;inset:0;z-index:2147483647;background:#0E1016;color:#F4F6FA;display:flex;align-items:center;justify-content:center;font-family:"Segoe UI",system-ui,sans-serif;padding:24px;';
    ov.innerHTML = `
      <div style="max-width:460px;width:100%;background:#161922;border:1px solid rgba(232,76,92,0.5);border-radius:18px;padding:32px;text-align:center;box-shadow:0 24px 72px rgba(0,0,0,0.55);">
        <div style="display:inline-block;padding:5px 12px;border-radius:999px;background:rgba(232,76,92,0.14);color:#E84C5C;font-size:12px;font-weight:600;margin-bottom:14px;">🔒 Focus Shield • Khóa cứng</div>
        <h1 style="margin:0 0 10px;font-size:21px;font-weight:700;">${platName} đã bị khóa</h1>
        <p style="margin:0;font-size:13.5px;line-height:1.6;color:#94A0B8;">${escapeHtml(verdict.reason)}<br>${remTxt}${eff.activeLabel ? ` (${escapeHtml(eff.activeLabel)})` : ''}.</p>
        ${studioBtn}
      </div>`;

    // On personal profile we clear the underlying feed DOM completely; on work profile keep fixed overlay so SPA links can recover.
    if (!isWorkProfile && document.documentElement) {
      document.documentElement.innerHTML = '';
      document.documentElement.appendChild(ov);
    } else if (document.body) {
      document.body.appendChild(ov);
    } else if (document.documentElement) {
      document.documentElement.appendChild(ov);
    }
  }

  function showIntentGate(verdict) {
    pauseAllMedia();
    if (activeOverlayKind === 'intent:' + verdict.platform || !document.body) return;
    removeOverlay();
    activeOverlayKind = 'intent:' + verdict.platform;

    let selectedMin = 10;
    const platName = verdict.platform === 'facebook' ? 'Facebook' : 'TikTok';
    const ov = document.createElement('div');
    ov.id = 'focus-social-overlay';
    ov.style.cssText = 'position:fixed;inset:0;z-index:2147483646;background:rgba(14,16,22,0.96);backdrop-filter:blur(12px);color:#F4F6FA;display:flex;align-items:center;justify-content:center;font-family:"Segoe UI",system-ui,sans-serif;padding:24px;';
    ov.innerHTML = `
      <div style="max-width:480px;width:100%;background:#161922;border:1px solid #282F42;border-radius:18px;padding:28px;box-shadow:0 24px 72px rgba(0,0,0,0.55);">
        <div style="display:inline-block;padding:5px 12px;border-radius:999px;background:rgba(79,139,255,0.14);color:#4F8BFF;font-size:12px;font-weight:600;margin-bottom:14px;">💼 Profile Công Việc • ${platName}</div>
        <h2 style="margin:0 0 8px;font-size:19px;font-weight:700;">Bạn mở link ${platName} này để làm việc gì?</h2>
        <p style="margin:0 0 16px;font-size:13px;line-height:1.55;color:#94A0B8;">Phiên ngắn tối đa 15 phút để kiểm tra link công việc. Hết giờ trang sẽ tự khóa lại.</p>
        <input id="fs-soc-input" type="text" placeholder="Ví dụ: Check comment video khách hàng..." maxlength="80" style="width:100%;box-sizing:border-box;background:#0E1016;border:1px solid #282F42;border-radius:10px;padding:11px 13px;color:#F4F6FA;font-size:14px;outline:none;" />
        <div style="display:flex;gap:8px;margin:14px 0 18px;">
          <button type="button" class="fs-soc-pill" data-min="5" style="flex:1;padding:9px 0;border-radius:10px;border:1px solid #282F42;background:#1F2433;color:#94A0B8;font-weight:600;cursor:pointer;">5 phút</button>
          <button type="button" class="fs-soc-pill active" data-min="10" style="flex:1;padding:9px 0;border-radius:10px;border:1px solid #4F8BFF;background:rgba(79,139,255,0.22);color:#F4F6FA;font-weight:600;cursor:pointer;">10 phút</button>
          <button type="button" class="fs-soc-pill" data-min="15" style="flex:1;padding:9px 0;border-radius:10px;border:1px solid #282F42;background:#1F2433;color:#94A0B8;font-weight:600;cursor:pointer;">15 phút</button>
        </div>
        <button type="button" id="fs-soc-submit" style="width:100%;padding:11px;border:none;border-radius:11px;background:#4F8BFF;color:#FFF;font-size:14px;font-weight:600;cursor:pointer;">Mở phiên làm việc ngắn</button>
        <div id="fs-soc-err" style="margin-top:8px;font-size:12.5px;color:#E84C5C;min-height:16px;"></div>
      </div>`;
    document.body.appendChild(ov);

    ov.querySelectorAll('.fs-soc-pill').forEach((btn) => {
      btn.addEventListener('click', () => {
        ov.querySelectorAll('.fs-soc-pill').forEach((b) => {
          b.style.borderColor = '#282F42';
          b.style.background = '#1F2433';
          b.style.color = '#94A0B8';
        });
        btn.style.borderColor = '#4F8BFF';
        btn.style.background = 'rgba(79,139,255,0.22)';
        btn.style.color = '#F4F6FA';
        selectedMin = Number(btn.dataset.min) || 10;
      });
    });

    const inp = ov.querySelector('#fs-soc-input');
    const err = ov.querySelector('#fs-soc-err');
    const submit = () => {
      const purpose = (inp.value || '').trim();
      if (purpose.length < 5) {
        err.textContent = 'Nhập rõ mục đích công việc (tối thiểu 5 ký tự).';
        return;
      }
      socialIntent = { purpose, platform: verdict.platform, expiresAt: Date.now() + selectedMin * 60 * 1000 };
      chrome.storage.local.set({ socialIntent });
      removeOverlay();
      unmuteMedia();
      evaluate();
    };
    ov.querySelector('#fs-soc-submit').addEventListener('click', submit);
    inp.addEventListener('keydown', (e) => { if (e.key === 'Enter') submit(); });
    setTimeout(() => inp.focus(), 50);
  }

  function injectWorkAntiScrollCss(active) {
    let styleEl = document.getElementById('focus-social-antiscroll');
    if (!active) {
      if (styleEl) styleEl.remove();
      return;
    }
    if (styleEl || !document.head) return;
    styleEl = document.createElement('style');
    styleEl.id = 'focus-social-antiscroll';
    // Hide TikTok next-video buttons & Facebook Reels/Stories strips when viewing a specific work link
    styleEl.textContent = `
      [data-e2e="arrow-right"], [data-e2e="arrow-left"], [data-e2e="recommend-list-item-container"],
      div[aria-label="Stories"], div[aria-label="Reels"] { display: none !important; }
    `;
    document.head.appendChild(styleEl);
  }

  function evaluate() {
    const eff = globalThis.FocusSchedule.computeEffectivePolicy(currentPolicy);
    if (!eff.locked) {
      removeOverlay();
      injectWorkAntiScrollCss(false);
      ensurePill();
      return;
    }

    const verdict = globalThis.FocusSocial.classifySocialUrl(location.href, isWorkProfile);
    if (!verdict || verdict.action === 'allow') {
      removeOverlay();
      injectWorkAntiScrollCss(false);
      ensurePill();
      return;
    }

    if (verdict.action === 'hard_block') {
      injectWorkAntiScrollCss(false);
      showHardBlock(verdict, eff);
      return;
    }

    // intent_gate
    if (!socialIntent || socialIntent.expiresAt <= Date.now() || socialIntent.platform !== verdict.platform) {
      injectWorkAntiScrollCss(true);
      showIntentGate(verdict);
      return;
    }

    removeOverlay();
    injectWorkAntiScrollCss(true);
    ensurePill();
  }

  function reportTitle() {
    if (document.visibilityState === 'visible' || document.hasFocus()) {
      chrome.runtime.sendMessage({ type: 'REPORT_SOCIAL_TITLE', title: document.title || location.hostname }, (resp) => {
        if (chrome.runtime.lastError || !resp?.policy) return;
        currentPolicy = resp.policy;
        evaluate();
      });
    }
  }

  chrome.storage.local.get(['focusPolicy', 'workProfile', 'socialIntent'], (res) => {
    if (res.focusPolicy) currentPolicy = res.focusPolicy;
    isWorkProfile = Boolean(res.workProfile);
    socialIntent = res.socialIntent || null;
    evaluate();
    reportTitle();
  });

  chrome.storage.onChanged.addListener((changes, area) => {
    if (area !== 'local') return;
    if (changes.focusPolicy?.newValue) currentPolicy = changes.focusPolicy.newValue;
    if (changes.workProfile !== undefined) isWorkProfile = Boolean(changes.workProfile.newValue);
    if (changes.socialIntent !== undefined) socialIntent = changes.socialIntent.newValue || null;
    evaluate();
  });

  document.addEventListener('DOMContentLoaded', () => { evaluate(); reportTitle(); });
  document.addEventListener('visibilitychange', () => { if (document.visibilityState === 'visible') reportTitle(); });

  setInterval(() => {
    if (location.href !== lastUrl) {
      lastUrl = location.href;
      evaluate();
    }
    if (activeOverlayKind) pauseAllMedia();
    ensurePill();
    if (socialIntent && socialIntent.expiresAt <= Date.now()) {
      socialIntent = null;
      chrome.storage.local.remove('socialIntent');
      evaluate();
    }
    reportTitle();
  }, 1200);
})();
