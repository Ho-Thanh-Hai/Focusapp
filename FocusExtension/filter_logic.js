// Pure Dual-Layer YouTube classifier (shared between content script and Node tests).
(function (root) {
  function normalizeText(str) {
    return String(str || '')
      .toLowerCase()
      .normalize('NFD')
      .replace(/[\u0300-\u036f]/g, '')
      .replace(/[đĐ]/g, 'd')
      .replace(/\s+/g, ' ')
      .trim();
  }

  // Tier-1 hard lock: unmistakable AI animation / movie recap / binge fiction patterns.
  // Intentionally avoids standalone "3d", "ai", or "animation" so Blender/Unity/AI engineering stay safe.
  const HARD_BLOCK_PATTERNS = [
    'tu tien', 'xuyen khong', 'trong sinh', 'he thong', 'mat the', 'tien hiep',
    'huyen huyen', 'do thi di nang', 'phan boi gia toc', 'bi gia toc ruong bo',
    'review phim', 'tom tat phim', 'thuyet minh phim', 'thuyet minh full',
    'vietsub full', 'full bo', 'tron bo', 'tong hop full', 'hoat hinh ai',
    'hoat hinh 3d', 'phim hoat hinh', 'hoat hinh trung quoc', 'phim 3d trung quoc',
    'donghua', 'meo ai', 'khi ai', 'co tich ai', 'sinh ton ai', 'ai story',
    'ai cat', 'ai animation short', 'brainrot', 'movie recap', 'anime recap',
    'full movie', 'ke chuyen kinh di', 'ke chuyen sinh ton', 'chuyen ma',
    'drama ai', 'truyen audio full', 'truyen tien hiep', 'nghe truyen dem khuya',
    'bi khinh thuong', 'kiet tac 3d', '#shorts'
  ];

  // Study/engineering context terms (accent-stripped).
  const STUDY_TERMS = [
    'tutorial', 'course', 'lecture', 'lesson', 'documentation', 'docs',
    'blender', 'unity', 'unreal', 'godot', 'three.js', 'threejs', 'opengl',
    'direct2d', 'directx', 'vulkan', 'shader', 'hlsl', 'glsl', 'rigging',
    'modeling', 'sculpting', 'uv unwrap', 'retopology', 'topology', 'weight paint',
    'c++', 'c#', 'csharp', 'cpp', 'python', 'javascript', 'typescript', 'rust',
    'golang', 'java', 'kotlin', 'swift', 'react', 'node.js', 'sql', 'git',
    'algorithm', 'data structure', 'machine learning', 'deep learning', 'neural network',
    'ui/ux', 'figma', 'photoshop', 'illustrator', 'after effects',
    'lap trinh', 'bai giang', 'huong dan', 'hoc tap', 'khoa hoc', 'thiet ke',
    'kien truc', 'giai thuat', 'toan', 'vat ly', 'hoa hoc', 'sinh hoc',
    'english', 'ielts', 'toeic', 'listening', 'speaking', 'grammar', 'vocabulary',
    'math', 'calculus', 'linear algebra', 'physics', 'stanford', 'mit opencourseware',
    'freecodecamp', 'cs50', 'devlog'
  ];

  const ENTERTAINMENT_CATEGORIES = new Set([
    'film & animation',
    'entertainment',
    'comedy',
    'gaming',
    'people & blogs',
    'phim va hoat anh',
    'giai tri',
    'hai kich',
    'tro choi',
    'moi nguoi va blog'
  ]);

  const EDU_CATEGORIES = new Set([
    'education',
    'science & technology',
    'howto & style',
    'giao duc',
    'khoa hoc va cong nghe',
    'huong dan va phong cach'
  ]);

  function hasAny(haystack, needles) {
    for (const raw of needles) {
      const n = normalizeText(raw);
      if (n && haystack.includes(n)) return n;
    }
    return '';
  }

  function classifyYouTubeVideo(input = {}) {
    const url = String(input.url || '').toLowerCase();
    if (url.includes('/shorts/')) {
      return { action: 'hard_block', reason: 'YouTube Shorts bị khóa cứng trong Giờ Khóa.' };
    }

    const titleNorm = normalizeText(input.title);
    const channelNorm = normalizeText(input.channel);
    const descNorm = normalizeText(input.description).slice(0, 800);
    const catNorm = normalizeText(input.category);
    const durationSec = Number(input.durationSec) || 0;
    const whitelist = Array.isArray(input.whitelist) ? input.whitelist : [];

    const headText = `${titleNorm} ${channelNorm}`;
    const hardHit = hasAny(headText, HARD_BLOCK_PATTERNS);
    if (hardHit) {
      return { action: 'hard_block', reason: `Khớp mẫu phim hoạt hình AI / giải trí cuốn ("${hardHit}").` };
    }

    // Check explicit study context (title + channel + start of description) + user whitelist
    const studyText = `${headText} ${descNorm}`;
    const isStudy = Boolean(hasAny(headText, STUDY_TERMS) || hasAny(headText, whitelist) || (EDU_CATEGORIES.has(catNorm) && Boolean(hasAny(studyText, STUDY_TERMS))));
    if (isStudy) {
      return { action: 'allow', reason: 'Video học tập / kỹ thuật hợp lệ.' };
    }

    // Explicit Education / Science & Tech / Howto without hard-block keywords is allowed.
    if (EDU_CATEGORIES.has(catNorm)) {
      return { action: 'allow', reason: 'Danh mục Giáo dục / Khoa học & Công nghệ.' };
    }

    // Tier-2 Gray Block: Entertainment/Film & Animation without study context
    if (ENTERTAINMENT_CATEGORIES.has(catNorm)) {
      return { action: 'gray_block', reason: `Danh mục giải trí/hoạt hình ("${input.category}") không có từ khóa học tập.` };
    }

    // Long videos (>= 45 min) with unknown/non-edu category and no study keywords
    if (durationSec >= 2700 && catNorm && !EDU_CATEGORIES.has(catNorm)) {
      return { action: 'gray_block', reason: 'Video dài trên 45 phút ngoài danh mục Giáo dục.' };
    }

    return { action: 'allow', reason: 'Không phát hiện dấu hiệu giải trí cấm.' };
  }

  const api = { normalizeText, classifyYouTubeVideo, HARD_BLOCK_PATTERNS, STUDY_TERMS };
  root.FocusFilter = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
