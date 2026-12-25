chrome.runtime.sendMessage({ type: 'GET_STATUS' }, (resp) => {
  const badge = document.getElementById('status-badge');
  const bridge = document.getElementById('bridge-status');
  const remain = document.getElementById('remain-text');
  const intentEl = document.getElementById('intent-text');

  if (chrome.runtime.lastError || !resp) {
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
});
