const badge = document.getElementById('status-badge');
const bridge = document.getElementById('bridge-status');
const remain = document.getElementById('remain-text');
const intentEl = document.getElementById('intent-text');
const workToggle = document.getElementById('work-toggle');
const workDesc = document.getElementById('work-desc');
const workErr = document.getElementById('work-err');

function render(resp) {
  if (!resp) {
    bridge.textContent = 'Không kết nối';
    return;
  }
  const eff = resp.effective || {};
  badge.textContent = eff.locked ? '🔒 Đang khóa' : '🔓 Tự do';
  badge.className = 'badge ' + (eff.locked ? 'lock' : 'free');
  bridge.textContent = eff.online ? '● Đã đồng bộ' : '○ Độc lập (cache)';

  if (eff.locked && eff.remainMinutes > 0) {
    const h = Math.floor(eff.remainMinutes / 60);
    const m = eff.remainMinutes % 60;
    remain.textContent = `${h > 0 ? `${h}h ` : ''}${m}p`;
  } else {
    remain.textContent = '—';
  }

  if (resp.ytIntent && resp.ytIntent.expiresAt > Date.now()) {
    const remMin = Math.ceil((resp.ytIntent.expiresAt - Date.now()) / 60000);
    intentEl.textContent = `${remMin}p (${resp.ytIntent.purpose.slice(0, 14)})`;
  } else {
    intentEl.textContent = 'Chưa mở';
  }

  workToggle.checked = Boolean(resp.workProfile);
  workToggle.disabled = Boolean(eff.locked);
  if (eff.locked) {
    workDesc.textContent = '🔒 Chỉ bật/tắt được khi ở ngoài Giờ Khóa.';
  } else {
    workDesc.textContent = 'Mở tự do YT Studio, TikTok Studio & Meta Business Suite; vẫn khóa cứng bảng tin giải trí.';
  }
}

chrome.runtime.sendMessage({ type: 'GET_STATUS' }, (resp) => {
  if (chrome.runtime.lastError) {
    bridge.textContent = 'Không kết nối';
    return;
  }
  render(resp);
});

workToggle.addEventListener('change', () => {
  workErr.textContent = '';
  const desired = workToggle.checked;
  chrome.runtime.sendMessage({ type: 'SET_WORK_PROFILE', enabled: desired }, (resp) => {
    if (chrome.runtime.lastError || !resp?.ok) {
      workToggle.checked = !desired;
      workErr.textContent = resp?.error || 'Không thể thay đổi trạng thái.';
    }
  });
});
