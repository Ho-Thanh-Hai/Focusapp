// Pure URL classifier for YouTube Studio, TikTok & Facebook on Personal vs Work profiles.
(function (root) {
  function parseUrl(urlStr) {
    try {
      return new URL(String(urlStr || ''));
    } catch (_) {
      return null;
    }
  }

  function isYouTubeStudioUrl(urlStr) {
    const u = parseUrl(urlStr);
    return Boolean(u && u.hostname.toLowerCase() === 'studio.youtube.com');
  }

  function classifyTikTokUrl(urlStr, isWorkProfile) {
    if (!isWorkProfile) {
      return { action: 'hard_block', platform: 'tiktok', reason: 'TikTok bị khóa cứng trên Profile cá nhân.' };
    }
    const u = parseUrl(urlStr);
    if (!u) return { action: 'hard_block', platform: 'tiktok', studioUrl: 'https://www.tiktok.com/tiktokstudio', reason: 'Đường dẫn không hợp lệ.' };

    const host = u.hostname.toLowerCase();
    const path = u.pathname.toLowerCase();

    // Always allow admin/studio/ads subdomains and creator paths
    if (
      host === 'ads.tiktok.com' ||
      host === 'business.tiktok.com' ||
      host === 'seller.tiktok.com' ||
      host.startsWith('seller-') ||
      host === 'studio.tiktok.com' ||
      path.startsWith('/tiktokstudio') ||
      path.startsWith('/creator-center') ||
      path.startsWith('/upload') ||
      path.startsWith('/business') ||
      path.startsWith('/login')
    ) {
      return { action: 'allow', platform: 'tiktok', reason: 'Công cụ quản trị TikTok.' };
    }

    // Hard-block feeds & infinite scroll pages even on Work Profile
    if (
      path === '/' || path === '' ||
      path.startsWith('/foryou') ||
      path.startsWith('/following') ||
      path.startsWith('/explore') ||
      path.startsWith('/live') ||
      path.startsWith('/friends') ||
      path.startsWith('/discover') ||
      path.startsWith('/tag/')
    ) {
      return {
        action: 'hard_block',
        platform: 'tiktok',
        studioUrl: 'https://www.tiktok.com/tiktokstudio',
        reason: 'Bảng tin đề xuất TikTok (For You / Explore / Live) luôn bị khóa cả trên Profile Công Việc.'
      };
    }

    // Specific channel or video URL (/@user or /@user/video/...) -> short Intent Gate
    if (path.startsWith('/@')) {
      return {
        action: 'intent_gate',
        platform: 'tiktok',
        maxMinutes: 15,
        studioUrl: 'https://www.tiktok.com/tiktokstudio',
        reason: 'Kiểm tra link kênh / video TikTok cụ thể.'
      };
    }

    return {
      action: 'hard_block',
      platform: 'tiktok',
      studioUrl: 'https://www.tiktok.com/tiktokstudio',
      reason: 'Trang TikTok không thuộc công cụ làm việc.'
    };
  }

  function classifyFacebookUrl(urlStr, isWorkProfile) {
    if (!isWorkProfile) {
      return { action: 'hard_block', platform: 'facebook', reason: 'Facebook bị khóa cứng trên Profile cá nhân.' };
    }
    const u = parseUrl(urlStr);
    if (!u) return { action: 'hard_block', platform: 'facebook', studioUrl: 'https://business.facebook.com/', reason: 'Đường dẫn không hợp lệ.' };

    const host = u.hostname.toLowerCase();
    const path = u.pathname.toLowerCase();

    // Always allow Meta Business Suite, Ads Manager & Developers
    if (
      host === 'business.facebook.com' ||
      host === 'adsmanager.facebook.com' ||
      host === 'developers.facebook.com' ||
      path.startsWith('/ads/manager') ||
      path.startsWith('/adsmanager') ||
      path.startsWith('/business') ||
      path.startsWith('/login')
    ) {
      return { action: 'allow', platform: 'facebook', reason: 'Công cụ quản trị Meta Business / Ads.' };
    }

    // Hard-block News Feed, Reels, Watch, Gaming, Stories, Marketplace even on Work Profile
    if (
      path === '/' || path === '' ||
      path === '/home.php' ||
      path.startsWith('/reel') ||
      path.startsWith('/watch') ||
      path.startsWith('/gaming') ||
      path.startsWith('/stories') ||
      path.startsWith('/marketplace') ||
      path.startsWith('/groups/feed') ||
      path.startsWith('/video')
    ) {
      return {
        action: 'hard_block',
        platform: 'facebook',
        studioUrl: 'https://business.facebook.com/',
        reason: 'Bảng tin News Feed / Reels / Watch của Facebook luôn bị khóa cả trên Profile Công Việc.'
      };
    }

    // Specific page / post / messages -> short Intent Gate
    return {
      action: 'intent_gate',
      platform: 'facebook',
      maxMinutes: 15,
      studioUrl: 'https://business.facebook.com/',
      reason: 'Mở trang / bài viết / tin nhắn công việc trên Facebook.'
    };
  }

  function classifySocialUrl(urlStr, isWorkProfile) {
    const u = parseUrl(urlStr);
    if (!u) return null;
    const host = u.hostname.toLowerCase();
    if (host.includes('tiktok.com')) return classifyTikTokUrl(urlStr, isWorkProfile);
    if (host.includes('facebook.com')) return classifyFacebookUrl(urlStr, isWorkProfile);
    return null;
  }

  const api = { isYouTubeStudioUrl, classifyTikTokUrl, classifyFacebookUrl, classifySocialUrl };
  root.FocusSocial = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
