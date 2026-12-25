// Content script for YouTube: Search-Only mode, Intent Gate, Dual-Layer AI animation filter, and title vouching.
(function () {
  const DEFAULT_POLICY = { locked: false, schedules: [], whitelist: [], blacklist: [], lastSyncTs: 0, online: false };
  let currentPolicy = { ...DEFAULT_POLICY };
  let effective = { locked: false, remainMinutes: 0, activeLabel: '' };
  let intentSession = null; // { purpose, expiresAt }
  let lastMeta = null;
  let grayUnlockedIds = new Set();
  let grayTimerHandle = null;
  let activeOverlayKind = '';
  let lastReportedBlockedId = '';

  function getVideoId(href = location.href) {
    try {
      const u = new URL(href);
      if (u.pathname.startsWith('/shorts/')) return 'shorts:' + u.pathname;
      return u.searchParams.get('v') || '';
    } catch (_) {
      return '';
    }
  }

  function pauseAllVideos() {
    document.querySelectorAll('video').forEach((v) => {
      try {
        v.pause();
        v.muted = true;
      } catch (_) {}
    });
  }

  function unmuteVideos() {
    document.querySelectorAll('video').forEach((v) => {
      try { v.muted = false; } catch (_) {}
    });
  }

  function removeOverlay() {
    const el = document.getElementById('focus-shield-overlay');
    if (el) el.remove();
    if (grayTimerHandle) {
      clearInterval(grayTimerHandle);
      grayTimerHandle = null;
    }
    activeOverlayKind = '';
  }

  function ensureHomeBanner() {
    const existing = document.getElementById('focus-shield-home-banner');
    const isHome = location.pathname === '/' || location.pathname === '';
    if (!effective.locked || !isHome) {
      if (existing) existing.remove();
      return;
    }
    if (existing || !document.body) return;
    const banner = document.createElement('div');
    banner.id = 'focus-shield-home-banner';
    const intentTxt = intentSession && intentSession.expiresAt > Date.now()
      ? `Mục đích phiên này: <strong>${escapeHtml(intentSession.purpose)}</strong>`
      : 'Gõ chính xác tài liệu học tập bạn cần tìm vào thanh tìm kiếm phía trên.';
    banner.innerHTML = `<h2>🎯 Chế độ Chỉ Tìm Kiếm</h2><p>Trang chủ đề xuất, Shorts và cột gợi ý bên phải đã được ẩn để bảo vệ thời gian tập trung.<br>${intentTxt}</p>`;
    const app = document.querySelector('ytd-browse[page-subtype="home"]') || document.body;
    app.prepend(banner);
  }

  function ensureIntentPill() {
    let pill = document.getElementById('focus-shield-pill');
    if (!effective.locked || !intentSession || intentSession.expiresAt <= Date.now()) {
      if (pill) pill.remove();
      return;
    }
    if (!document.body) return;
    if (!pill) {
      pill = document.createElement('div');
      pill.id = 'focus-shield-pill';
      document.body.appendChild(pill);
    }
    const remSec = Math.max(0, Math.floor((intentSession.expiresAt - Date.now()) / 1000));
    const mm = String(Math.floor(remSec / 60)).padStart(2, '0');
    const ss = String(remSec % 60).padStart(2, '0');
    pill.innerHTML = `<span class="fs-dot"></span><span>${escapeHtml(intentSession.purpose.slice(0, 26))}</span><span>·</span><span>${mm}:${ss}</span>`;
  }

  function escapeHtml(s) {
    return String(s || '').replace(/[&<>"']/g, (c) => ({
      '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
    }[c]));
  }

  function showIntentGate() {
    if (activeOverlayKind === 'intent' || !document.body) return;
    removeOverlay();
    pauseAllVideos();
    activeOverlayKind = 'intent';

    let selectedMin = 30;
    const ov = document.createElement('div');
    ov.id = 'focus-shield-overlay';
    ov.className = 'fs-overlay';
    ov.innerHTML = `
      <div class="fs-card">
        <div class="fs-badge">🎯 Cổng Mục Đích YouTube</div>
        <h2 class="fs-title">Bạn vào YouTube để học hoặc tìm gì?</h2>
        <p class="fs-sub">Nhập ngắn gọn mục tiêu tra cứu và chọn thời lượng phiên. Hết giờ video sẽ tự dừng để tránh trôi thời gian vô thức.</p>
        <input id="fs-intent-input" class="fs-input" type="text" placeholder="Ví dụ: Học Blender rigging, tìm tài liệu C++ Direct2D..." maxlength="100" />
        <div class="fs-pills">
          <button type="button" class="fs-pill" data-min="15">15 phút</button>
          <button type="button" class="fs-pill active" data-min="30">30 phút</button>
          <button type="button" class="fs-pill" data-min="60">60 phút</button>
        </div>
        <button type="button" id="fs-intent-submit" class="fs-btn">Bắt đầu phiên học</button>
        <div id="fs-intent-err" class="fs-error"></div>
      </div>`;
    document.body.appendChild(ov);

    ov.querySelectorAll('.fs-pill').forEach((btn) => {
      btn.addEventListener('click', () => {
        ov.querySelectorAll('.fs-pill').forEach((b) => b.classList.remove('active'));
        btn.classList.add('active');
        selectedMin = Number(btn.dataset.min) || 30;
      });
    });

    const input = ov.querySelector('#fs-intent-input');
    const err = ov.querySelector('#fs-intent-err');
    const submit = () => {
      const purpose = (input.value || '').trim();
      if (purpose.length < 6) {
        err.textContent = 'Vui lòng nhập rõ mục đích ít nhất 6 ký tự.';
        return;
      }
      intentSession = { purpose, expiresAt: Date.now() + selectedMin * 60 * 1000 };
      chrome.storage.local.set({ ytIntent: intentSession });
      removeOverlay();
      unmuteVideos();
      evaluatePage();
    };
    ov.querySelector('#fs-intent-submit').addEventListener('click', submit);
    input.addEventListener('keydown', (e) => { if (e.key === 'Enter') submit(); });
    setTimeout(() => input.focus(), 50);
  }

  function showHardBlock(reason, title) {
    pauseAllVideos();
    const vid = getVideoId();
    if (vid && lastReportedBlockedId !== vid) {
      lastReportedBlockedId = vid;
      chrome.runtime.sendMessage({ type: 'LOG_EVENT', event: 'blocked_video', videoTitle: title || document.title, reason }).catch(() => {});
    }
    if (activeOverlayKind === 'hard' || !document.body) return;
    removeOverlay();
    activeOverlayKind = 'hard';

    const ov = document.createElement('div');
    ov.id = 'focus-shield-overlay';
    ov.className = 'fs-overlay';
    ov.innerHTML = `
      <div class="fs-card fs-hard">
        <div class="fs-badge">🛡️ Khóa cứng Cấp 1</div>
        <h2 class="fs-title">Video giải trí / hoạt hình AI đã bị chặn</h2>
        <p class="fs-sub">${escapeHtml(reason)}<br>Video thuộc nhóm khóa cứng nên không có nút xin mở trong Giờ Khóa.</p>
        <button type="button" id="fs-back-search" class="fs-btn">← Quay lại Trang tìm kiếm</button>
      </div>`;
    document.body.appendChild(ov);
    ov.querySelector('#fs-back-search').addEventListener('click', () => {
      location.href = 'https://www.youtube.com/';
    });
  }

  function showGrayBlock(reason, videoId, title) {
    pauseAllVideos();
    if (activeOverlayKind === 'gray:' + videoId || !document.body) return;
    removeOverlay();
    activeOverlayKind = 'gray:' + videoId;

    const ov = document.createElement('div');
    ov.id = 'focus-shield-overlay';
    ov.className = 'fs-overlay';
    ov.innerHTML = `
      <div class="fs-card fs-gray">
        <div class="fs-badge">⚠️ Vùng xám — Cần xác nhận</div>
        <h2 class="fs-title">Video này không rõ là tài liệu học tập</h2>
        <p class="fs-sub">${escapeHtml(reason)}<br>Nếu đây thực sự là tài liệu học bị gắn nhầm nhãn, bạn có thể xin mở riêng 1 video này sau 30 giây chờ.</p>
        <button type="button" id="fs-gray-back" class="fs-btn">← Quay lại Tìm kiếm</button>
        <button type="button" id="fs-gray-request" class="fs-btn fs-btn-warn">Đây là tài liệu học — Xin mở khóa 1 video (Chờ 30s)</button>
        <div id="fs-gray-panel" style="display:none;margin-top:14px;">
          <textarea id="fs-gray-reason" class="fs-textarea" rows="2" placeholder="Ghi rõ lý do học tập cho video này (ít nhất 10 ký tự)..."></textarea>
          <button type="button" id="fs-gray-unlock" class="fs-btn" style="margin-top:10px;" disabled>Chờ 30s...</button>
          <div id="fs-gray-err" class="fs-error"></div>
        </div>
      </div>`;
    document.body.appendChild(ov);

    ov.querySelector('#fs-gray-back').addEventListener('click', () => {
      location.href = 'https://www.youtube.com/';
    });

    ov.querySelector('#fs-gray-request').addEventListener('click', (e) => {
      e.target.style.display = 'none';
      const panel = ov.querySelector('#fs-gray-panel');
      panel.style.display = 'block';
      const unlockBtn = ov.querySelector('#fs-gray-unlock');
      const reasonInput = ov.querySelector('#fs-gray-reason');
      const errEl = ov.querySelector('#fs-gray-err');
      let remain = 30;

      const updateBtn = () => {
        if (remain > 0) {
          unlockBtn.disabled = true;
          unlockBtn.textContent = `Vui lòng chờ ${remain} giây...`;
        } else {
          unlockBtn.disabled = false;
          unlockBtn.textContent = '✓ Mở riêng video này';
        }
      };
      updateBtn();
      grayTimerHandle = setInterval(() => {
        remain--;
        updateBtn();
        if (remain <= 0) {
          clearInterval(grayTimerHandle);
          grayTimerHandle = null;
        }
      }, 1000);

      unlockBtn.addEventListener('click', () => {
        const txt = (reasonInput.value || '').trim();
        if (remain > 0) return;
        if (txt.length < 10) {
          errEl.textContent = 'Vui lòng ghi rõ lý do học tập (tối thiểu 10 ký tự).';
          return;
        }
        grayUnlockedIds.add(videoId);
        chrome.runtime.sendMessage({ type: 'LOG_EVENT', event: 'gray_unlock', videoTitle: title || document.title, reason: txt }).catch(() => {});
        removeOverlay();
        unmuteVideos();
      });
    });
  }

  function applyDomLockAttr() {
    document.documentElement.setAttribute('data-focus-shield', effective.locked ? 'locked' : 'free');
  }

  function evaluatePage() {
    effective = globalThis.FocusSchedule.computeEffectivePolicy(currentPolicy);
    // Allow YouTube Studio freely (no Search-Only hiding, no Intent Gate), only keep title vouching active.
    if (location.hostname.toLowerCase() === 'studio.youtube.com') {
      document.documentElement.setAttribute('data-focus-shield', 'free');
      removeOverlay();
      return;
    }
    applyDomLockAttr();

    if (!effective.locked) {
      removeOverlay();
      ensureHomeBanner();
      ensureIntentPill();
      return;
    }

    // Immediate hard block for Shorts
    if (location.pathname.startsWith('/shorts/')) {
      showHardBlock('YouTube Shorts bị khóa cứng trong Giờ Khóa.', document.title);
      return;
    }

    ensureHomeBanner();
    ensureIntentPill();

    // Check Intent Gate session
    if (!intentSession || intentSession.expiresAt <= Date.now()) {
      showIntentGate();
      return;
    }

    const vid = getVideoId();
    if (!vid) {
      if (activeOverlayKind) removeOverlay();
      return;
    }

    // If explicitly gray-unlocked for this single video, allow it.
    if (grayUnlockedIds.has(vid)) {
      if (activeOverlayKind) removeOverlay();
      return;
    }

    // Combine latest player metadata + DOM title
    const meta = (lastMeta && lastMeta.videoId === vid) ? lastMeta : {
      videoId: vid,
      title: document.title.replace(/\s*-\s*YouTube$/i, ''),
      channel: '',
      description: '',
      category: '',
      durationSec: 0
    };

    const verdict = globalThis.FocusFilter.classifyYouTubeVideo({
      url: location.href,
      title: meta.title || document.title,
      channel: meta.channel,
      description: meta.description,
      category: meta.category,
      durationSec: meta.durationSec,
      whitelist: currentPolicy.whitelist || []
    });

    if (verdict.action === 'hard_block') {
      showHardBlock(verdict.reason, meta.title);
    } else if (verdict.action === 'gray_block') {
      showGrayBlock(verdict.reason, vid, meta.title);
    } else if (activeOverlayKind && activeOverlayKind !== 'intent') {
      removeOverlay();
      unmuteVideos();
    }
  }

  function reportTitle() {
    if (document.visibilityState === 'visible' || document.hasFocus()) {
      chrome.runtime.sendMessage({ type: 'REPORT_YT_TITLE', title: document.title || 'YouTube' }, (resp) => {
        if (chrome.runtime.lastError || !resp?.policy) return;
        currentPolicy = resp.policy;
        evaluatePage();
      });
    }
  }

  // Listen to MAIN world player metadata
  window.addEventListener('message', (e) => {
    if (e.source === window && e.data && e.data.source === 'focus-shield-meta') {
      lastMeta = e.data;
      evaluatePage();
    }
  });

  // React immediately to SPA navigations & storage updates
  window.addEventListener('yt-navigate-finish', () => {
    window.postMessage({ source: 'focus-shield-request-meta' }, '*');
    evaluatePage();
    reportTitle();
  });

  chrome.storage.onChanged.addListener((changes, area) => {
    if (area !== 'local') return;
    if (changes.focusPolicy?.newValue) {
      currentPolicy = changes.focusPolicy.newValue;
      evaluatePage();
    }
    if (changes.ytIntent) {
      intentSession = changes.ytIntent.newValue || null;
      evaluatePage();
    }
  });

  // Instant document_start load from cache to avoid thumbnail flicker
  chrome.storage.local.get(['focusPolicy', 'ytIntent'], (res) => {
    if (res.focusPolicy) currentPolicy = res.focusPolicy;
    if (res.ytIntent) intentSession = res.ytIntent;
    evaluatePage();
    reportTitle();
  });

  // Observe <title> changes for instant Focus Pro window vouching
  const titleObs = new MutationObserver(() => reportTitle());
  const headWatch = () => {
    const t = document.querySelector('title');
    if (t) titleObs.observe(t, { childList: true, subtree: true, characterData: true });
  };
  document.addEventListener('DOMContentLoaded', () => {
    headWatch();
    evaluatePage();
    reportTitle();
  });
  document.addEventListener('visibilitychange', () => {
    if (document.visibilityState === 'visible') reportTitle();
  });

  // Periodic guard for paused blocked videos, session expiry & title heartbeat
  setInterval(() => {
    if (activeOverlayKind) pauseAllVideos();
    ensureIntentPill();
    if (effective.locked && intentSession && intentSession.expiresAt <= Date.now()) {
      intentSession = null;
      chrome.storage.local.remove('ytIntent');
      evaluatePage();
    }
    reportTitle();
  }, 1200);
})();
