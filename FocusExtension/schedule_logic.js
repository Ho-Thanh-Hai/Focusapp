// Pure schedule evaluator mirroring C++ Storage::EvaluateScheduleAt.
(function (root) {
  function formatMinutesHHMM(mins) {
    const m = ((mins % 1440) + 1440) % 1440;
    const h = Math.floor(m / 60);
    const r = m % 60;
    return `${String(h).padStart(2, '0')}:${String(r).padStart(2, '0')}`;
  }

  function evaluateScheduleAt(schedules, jsDay, nowMin) {
    const res = { locked: false, remainMinutes: 0, activeLabel: '' };
    if (!Array.isArray(schedules)) return res;

    // jsDay: 0=Sun..6=Sat -> bit 0=Mon..6=Sun
    const dayBit = jsDay === 0 ? 6 : jsDay - 1;
    const prevDayBit = (dayBit + 6) % 7;

    for (const s of schedules) {
      if (!s || !s.enabled) continue;
      const mask = (s.dayMask ?? 0) & 0x7f;
      if (mask === 0) continue;

      const startMin = Number(s.startMin);
      const endMin = Number(s.endMin);
      if (!Number.isFinite(startMin) || !Number.isFinite(endMin)) continue;

      let active = false;
      let remain = 0;
      if (startMin === endMin) {
        if (mask & (1 << dayBit)) {
          active = true;
          remain = 1440 - nowMin;
        }
      } else if (startMin < endMin) {
        if ((mask & (1 << dayBit)) && nowMin >= startMin && nowMin < endMin) {
          active = true;
          remain = endMin - nowMin;
        }
      } else {
        // Overnight slot: evening uses today's mask, early morning uses yesterday's mask.
        if ((mask & (1 << dayBit)) && nowMin >= startMin) {
          active = true;
          remain = 1440 - nowMin + endMin;
        } else if ((mask & (1 << prevDayBit)) && nowMin < endMin) {
          active = true;
          remain = endMin - nowMin;
        }
      }

      if (active && (!res.locked || remain > res.remainMinutes)) {
        res.locked = true;
        res.remainMinutes = remain;
        res.activeLabel = `${formatMinutesHHMM(startMin)} → ${formatMinutesHHMM(endMin)}`;
      }
    }
    return res;
  }

  function evaluateNow(schedules, dateObj = new Date()) {
    return evaluateScheduleAt(schedules, dateObj.getDay(), dateObj.getHours() * 60 + dateObj.getMinutes());
  }

  function computeEffectivePolicy(cached, nowDate = new Date()) {
    const policy = cached && typeof cached === 'object' ? cached : {};
    if (policy.emergencyOverride === true) {
      return { locked: false, remainMinutes: 0, activeLabel: '', online: Boolean(policy.online), reason: 'emergency_override' };
    }
    const sched = evaluateNow(policy.schedules || [], nowDate);
    if (sched.locked) {
      return { locked: true, remainMinutes: sched.remainMinutes, activeLabel: sched.activeLabel, online: Boolean(policy.online), reason: 'schedule' };
    }
    // Recent Focus Pro heartbeat can also lock during active Pomodoro/Focus session outside scheduled hours.
    const recentSync = typeof policy.lastSyncTs === 'number' && (nowDate.getTime() - policy.lastSyncTs) < 8000;
    if (recentSync && policy.locked) {
      return { locked: true, remainMinutes: policy.remainMin || 0, activeLabel: 'Phiên Focus', online: true, reason: 'focus_session' };
    }
    return { locked: false, remainMinutes: 0, activeLabel: '', online: recentSync, reason: 'free' };
  }

  const api = { formatMinutesHHMM, evaluateScheduleAt, evaluateNow, computeEffectivePolicy };
  root.FocusSchedule = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
