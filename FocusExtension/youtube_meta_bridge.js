// Runs in MAIN world to read YouTube's live SPA player microformat metadata.
(function () {
  function extractAndPost() {
    try {
      const url = new URL(location.href);
      const videoId = url.searchParams.get('v') || '';
      const player = document.getElementById('movie_player');
      let pr = null;

      if (player && typeof player.getPlayerResponse === 'function') {
        pr = player.getPlayerResponse();
      }
      if (!pr || !pr.videoDetails || (videoId && pr.videoDetails.videoId !== videoId)) {
        if (window.ytInitialPlayerResponse && (!videoId || window.ytInitialPlayerResponse.videoDetails?.videoId === videoId)) {
          pr = window.ytInitialPlayerResponse;
        }
      }

      const mf = pr?.microformat?.playerMicroformatRenderer || {};
      const vd = pr?.videoDetails || {};
      window.postMessage({
        source: 'focus-shield-meta',
        videoId: vd.videoId || videoId,
        title: vd.title || mf.title?.simpleText || document.title || '',
        channel: vd.author || mf.ownerChannelName || '',
        description: vd.shortDescription || mf.description?.simpleText || '',
        category: mf.category || '',
        durationSec: Number(vd.lengthSeconds || mf.lengthSeconds || 0)
      }, '*');
    } catch (_) {
      // Ignore transient SPA states
    }
  }

  window.addEventListener('yt-navigate-finish', () => setTimeout(extractAndPost, 120));
  window.addEventListener('yt-page-data-updated', () => setTimeout(extractAndPost, 120));
  window.addEventListener('message', (e) => {
    if (e.source === window && e.data && e.data.source === 'focus-shield-request-meta') {
      extractAndPost();
    }
  });
  setTimeout(extractAndPost, 250);
  setInterval(extractAndPost, 2500);
})();
