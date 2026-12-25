const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');

const extDir = path.resolve(__dirname, '..');
const { evaluateScheduleAt, computeEffectivePolicy } = require(path.join(extDir, 'schedule_logic.js'));
const { classifyYouTubeVideo } = require(path.join(extDir, 'filter_logic.js'));
const { isYouTubeStudioUrl, classifyTikTokUrl, classifyFacebookUrl } = require(path.join(extDir, 'social_work_logic.js'));

// 1. Validate manifest.json
const manifest = JSON.parse(fs.readFileSync(path.join(extDir, 'manifest.json'), 'utf8'));
assert.equal(manifest.manifest_version, 3);
assert.ok(manifest.host_permissions.includes('http://127.0.0.1:49215/*'));

// 2. Schedule parity tests (exact match with C++ RunSelfTests)
const daySlots = [{ startMin: 7 * 60 + 30, endMin: 11 * 60 + 30, dayMask: 0x1f, enabled: true }];
assert.equal(evaluateScheduleAt(daySlots, 1, 9 * 60).locked, true);
assert.equal(evaluateScheduleAt(daySlots, 1, 9 * 60).remainMinutes, 150);
assert.equal(evaluateScheduleAt(daySlots, 1, 11 * 60 + 30).locked, false);
assert.equal(evaluateScheduleAt(daySlots, 0, 9 * 60).locked, false);

const nightSlots = [{ startMin: 22 * 60 + 30, endMin: 7 * 60, dayMask: 0x10, enabled: true }]; // Fri only
assert.equal(evaluateScheduleAt(nightSlots, 5, 23 * 60 + 15).locked, true);
assert.equal(evaluateScheduleAt(nightSlots, 5, 23 * 60 + 15).remainMinutes, 465);
assert.equal(evaluateScheduleAt(nightSlots, 6, 2 * 60 + 30).locked, true);
assert.equal(evaluateScheduleAt(nightSlots, 6, 2 * 60 + 30).remainMinutes, 270);
assert.equal(evaluateScheduleAt(nightSlots, 6, 7 * 60).locked, false);
assert.equal(evaluateScheduleAt(nightSlots, 6, 23 * 60).locked, false);

assert.equal(evaluateScheduleAt([{ startMin: 0, endMin: 1439, dayMask: 0x7f, enabled: false }], 3, 720).locked, false);

// Offline schedule fallback & emergencyOverride
assert.equal(computeEffectivePolicy({ schedules: daySlots, lastSyncTs: 0, locked: false }, new Date(2026, 11, 21, 9, 0)).locked, true); // Mon 09:00
assert.equal(computeEffectivePolicy({ schedules: daySlots, emergencyOverride: true, lastSyncTs: Date.now() }, new Date(2026, 11, 21, 9, 0)).locked, false);

// 3. Dual-layer YouTube classifier tests
const hardCases = [
  { url: 'https://www.youtube.com/watch?v=1', title: 'Hoạt hình 3D Tu Tiên Phàm Nhân Full 5 Tiếng', category: 'Film & Animation' },
  { url: 'https://www.youtube.com/watch?v=2', title: 'Tóm tắt phim Xuyên Không Hệ Thống', category: 'Entertainment' },
  { url: 'https://www.youtube.com/watch?v=3', title: 'Mèo AI kể chuyện sinh tồn', category: 'Pets & Animals' },
  { url: 'https://www.youtube.com/shorts/abc123', title: 'Quick tip', category: 'Education' },
  { url: 'https://www.youtube.com/watch?v=4', title: 'Review phim donghua cực cuốn', category: 'Film & Animation' }
];
for (const c of hardCases) {
  assert.equal(classifyYouTubeVideo(c).action, 'hard_block', `Expected hard_block for: ${c.title}`);
}

const grayCases = [
  { url: 'https://www.youtube.com/watch?v=5', title: 'Kẻ Phản Bội Cuối Cùng - Tập Cuối', category: 'Film & Animation', durationSec: 1200 },
  { url: 'https://www.youtube.com/watch?v=6', title: 'Chàng trai và cái kết bất ngờ', category: 'Entertainment', durationSec: 10800 }
];
for (const c of grayCases) {
  assert.equal(classifyYouTubeVideo(c).action, 'gray_block', `Expected gray_block for: ${c.title}`);
}

const allowCases = [
  { url: 'https://www.youtube.com/watch?v=7', title: 'Blender 3D Character Rigging & Animation Tutorial', category: 'Film & Animation', durationSec: 3600 },
  { url: 'https://www.youtube.com/watch?v=8', title: 'Unity AI Pathfinding C# Full Course 2 Hours', category: 'Science & Technology', durationSec: 7200 },
  { url: 'https://www.youtube.com/watch?v=9', title: 'C++ Direct2D Game Programming Lecture', category: 'Education', durationSec: 5400 },
  { url: 'https://www.youtube.com/watch?v=10', title: 'IELTS Listening Practice Test', category: 'Education', durationSec: 1800 }
];
for (const c of allowCases) {
  assert.equal(classifyYouTubeVideo(c).action, 'allow', `Expected allow for: ${c.title}`);
}

// 4. Work Profile classifier tests (YouTube Studio, TikTok, Facebook)
assert.equal(isYouTubeStudioUrl('https://studio.youtube.com/channel/UC123'), true);
assert.equal(isYouTubeStudioUrl('https://www.youtube.com/watch?v=1'), false);

// Personal profile always hard-blocks TikTok & Facebook
assert.equal(classifyTikTokUrl('https://www.tiktok.com/tiktokstudio', false).action, 'hard_block');
assert.equal(classifyFacebookUrl('https://business.facebook.com/', false).action, 'hard_block');

// Work profile allows Studio/Business, blocks feeds, gates specific links
assert.equal(classifyTikTokUrl('https://www.tiktok.com/tiktokstudio/upload', true).action, 'allow');
assert.equal(classifyTikTokUrl('https://ads.tiktok.com/i18n/dashboard', true).action, 'allow');
assert.equal(classifyTikTokUrl('https://www.tiktok.com/foryou', true).action, 'hard_block');
assert.equal(classifyTikTokUrl('https://www.tiktok.com/', true).action, 'hard_block');
assert.equal(classifyTikTokUrl('https://www.tiktok.com/@mychannel/video/123', true).action, 'intent_gate');

assert.equal(classifyFacebookUrl('https://business.facebook.com/latest/home', true).action, 'allow');
assert.equal(classifyFacebookUrl('https://adsmanager.facebook.com/adsmanager', true).action, 'allow');
assert.equal(classifyFacebookUrl('https://www.facebook.com/', true).action, 'hard_block');
assert.equal(classifyFacebookUrl('https://www.facebook.com/reel/123', true).action, 'hard_block');
assert.equal(classifyFacebookUrl('https://www.facebook.com/watch', true).action, 'hard_block');
assert.equal(classifyFacebookUrl('https://www.facebook.com/mybusinesspage', true).action, 'intent_gate');

console.log('ALL EXTENSION TESTS PASSED');
