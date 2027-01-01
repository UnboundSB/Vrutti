// =============================================================================
// Vrutti — site behavior.
//
// Plain JavaScript, no dependencies. Two jobs, nothing else:
//
//   1. the latest release, fetched from GitHub and wired into every download
//      link (the current release is baked into the markup as the fallback),
//   2. copy buttons on code blocks.
//
// The page reads perfectly with this file absent.
// =============================================================================

(function () {
  'use strict';

  // -----------------------------------------------------------------------------
  // Latest release.
  // -----------------------------------------------------------------------------

  (function () {
    if (!window.fetch) return;

    var API = 'https://api.github.com/repos/UnboundSB/Vrutti/releases?per_page=20';
    var FALLBACK_URL = 'https://github.com/UnboundSB/Vrutti/releases/latest';
    var CACHE_KEY = 'vrutti.latest-release';
    var CACHE_TTL = 10 * 60 * 1000;

    function cached() {
      try {
        var raw = window.sessionStorage.getItem(CACHE_KEY);
        if (!raw) return null;
        var box = JSON.parse(raw);
        if (!box || !box.release || Date.now() - box.at > CACHE_TTL) return null;
        return box.release;
      } catch (e) {
        return null;
      }
    }

    function remember(release) {
      try {
        window.sessionStorage.setItem(CACHE_KEY, JSON.stringify({ at: Date.now(), release: release }));
      } catch (e) { /* storage unavailable */ }
    }

    function parseVersion(release) {
      var sources = [release.tag_name, release.name];
      var assets = release.assets || [];
      for (var a = 0; a < assets.length; a++) sources.push(assets[a].name);
      for (var i = 0; i < sources.length; i++) {
        var m = /(\d+\.\d+\.\d+)/.exec(sources[i] || '');
        if (m) return m[1];
      }
      return null;
    }

    function parseCodename(release, version) {
      var assets = release.assets || [];
      for (var i = 0; i < assets.length; i++) {
        var m = /^Vrutti[_-]Alpha[_-][\d.]+[_-]([A-Za-z][A-Za-z0-9]*)[_-]Setup\.exe$/i.exec(assets[i].name || '');
        if (m) return m[1];
      }
      if (release.name && version) {
        var tail = release.name.split(version).pop() || '';
        tail = tail.replace(/[^A-Za-z0-9]+/g, ' ').replace(/^\s+|\s+$/g, '');
        if (tail) return tail.replace(/\s+/g, '');
      }
      return null;
    }

    function pickInstaller(release) {
      var assets = release.assets || [];
      var fallback = null;
      for (var i = 0; i < assets.length; i++) {
        var name = assets[i].name || '';
        if (!/\.exe$/i.test(name)) continue;
        if (/setup|installer/i.test(name)) return assets[i];
        if (!fallback) fallback = assets[i];
      }
      return fallback;
    }

    function formatSize(bytes) {
      if (typeof bytes !== 'number' || !isFinite(bytes) || bytes <= 0) return null;
      return Math.round(bytes / 1048576) + ' MB';
    }

    function formatDate(iso) {
      var d = new Date(iso);
      if (isNaN(d.getTime())) return null;
      var months = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun',
        'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];
      return d.getUTCDate() + ' ' + months[d.getUTCMonth()] + ' ' + d.getUTCFullYear();
    }

    // "v2.10.1" -> [2, 10, 1], for ranking candidate releases.
    function semver(text) {
      var m = /(\d+)\.(\d+)\.(\d+)/.exec(text || '');
      return m ? [+m[1], +m[2], +m[3]] : null;
    }

    function newer(a, b) {
      for (var i = 0; i < 3; i++) {
        if (a[i] !== b[i]) return a[i] > b[i];
      }
      return false;
    }

    // Newest non-draft release wins, ranked by the version in its tag, name or
    // installer asset — a prerelease flag or an out-of-order publish date cannot
    // steer the page to an older build.
    function pickLatest(releases) {
      if (!Array.isArray(releases)) return null;
      var best = null;
      var bestKey = null;
      for (var i = 0; i < releases.length; i++) {
        var r = releases[i];
        if (!r || r.draft || r.message) continue;
        var v = semver(r.tag_name) || semver(r.name);
        if (!v) {
          var assets = r.assets || [];
          for (var a = 0; a < assets.length && !v; a++) v = semver(assets[a].name);
        }
        var key = v || [0, 0, 0];
        if (!best || newer(key, bestKey)) {
          best = r;
          bestKey = key;
        }
      }
      return best;
    }

    function applyRelease(release) {
      if (!release || typeof release !== 'object') return;

      var version = parseVersion(release);
      var codename = parseCodename(release, version);
      var installer = pickInstaller(release);
      var size = installer ? formatSize(installer.size) : null;
      var date = formatDate(release.published_at);
      var tag = release.tag_name || '';
      var releaseUrl = release.html_url ||
        (tag ? 'https://github.com/UnboundSB/Vrutti/releases/tag/' + encodeURIComponent(tag) : null);
      var sourceUrl = tag
        ? 'https://github.com/UnboundSB/Vrutti/archive/refs/tags/' + encodeURIComponent(tag) + '.tar.gz'
        : null;

      function setText(selector, value) {
        if (!value) return;
        var nodes = document.querySelectorAll(selector);
        for (var n = 0; n < nodes.length; n++) nodes[n].textContent = value;
      }

      function setHref(selector, url) {
        if (!url) return;
        var nodes = document.querySelectorAll(selector);
        for (var n = 0; n < nodes.length; n++) nodes[n].setAttribute('href', url);
      }

      setText('[data-release="version"]', version);
      setText('[data-release="codename"]', codename);
      setText('[data-release="published"]', date);

      if (installer) {
        setHref('[data-release="download"]', installer.browser_download_url);
        setText('[data-release="asset"]', installer.name);
        setText('[data-release="size"]', size);
      }

      setHref('[data-release="release"]', releaseUrl);
      setHref('[data-release="source"]', sourceUrl);

      // The baked checksum belongs to the baked build. If a newer release is
      // detected and its notes carry a SHA-256, use it; otherwise say where the
      // checksum for that build is published instead of showing a stale one.
      var shaNodes = document.querySelectorAll('[data-release="sha"]');
      if (shaNodes.length) {
        var block = shaNodes[0].parentNode;
        while (block && !block.hasAttribute('data-release-sha')) block = block.parentNode;
        var baked = block ? block.getAttribute('data-release-sha') : null;
        var fromNotes = /\b[a-f0-9]{64}\b/i.exec(release.body || '');
        var shaText = null;
        if (fromNotes) shaText = '# ' + fromNotes[0].toLowerCase();
        else if (version && baked && version !== baked) {
          shaText = '# SHA-256 for ' + version + ' is published with the release notes';
        }
        if (shaText) {
          for (var s = 0; s < shaNodes.length; s++) shaNodes[s].textContent = shaText;
        }
      }
    }

    function load() {
      var hit = cached();
      if (hit) {
        applyRelease(hit);
        return;
      }
      window
        .fetch(API, { headers: { Accept: 'application/vnd.github+json' } })
        .then(function (res) {
          if (!res.ok) throw new Error('release lookup failed: ' + res.status);
          return res.json();
        })
        .then(function (releases) {
          var release = pickLatest(releases);
          if (!release) return;
          remember(release);
          applyRelease(release);
        })
        .catch(function () {
          // The network failed: at least steer every download button at the
          // releases page instead of an installer that may no longer exist.
          var nodes = document.querySelectorAll('[data-release="download"]');
          for (var n = 0; n < nodes.length; n++) {
            nodes[n].setAttribute('href', FALLBACK_URL);
          }
        });
    }

    load();
  })();

  // -----------------------------------------------------------------------------
  // Copy buttons on code blocks.
  // -----------------------------------------------------------------------------

  function copyText(text, done) {
    if (navigator.clipboard && navigator.clipboard.writeText) {
      navigator.clipboard.writeText(text).then(done, function () { fallback(); });
    } else {
      fallback();
    }

    function fallback() {
      var area = document.createElement('textarea');
      area.value = text;
      area.setAttribute('readonly', '');
      area.style.position = 'fixed';
      area.style.left = '-9999px';
      document.body.appendChild(area);
      area.select();
      try { document.execCommand('copy'); } catch (e) { /* no clipboard */ }
      document.body.removeChild(area);
      done();
    }
  }

  function makeButton(label) {
    var btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'code-copy';
    btn.textContent = label;
    btn.addEventListener('click', function () {
      copyText(btn.__text, function () {
        btn.classList.add('is-ok');
        btn.textContent = 'Copied';
        window.setTimeout(function () {
          btn.classList.remove('is-ok');
          btn.textContent = label;
        }, 1600);
      });
    });
    return btn;
  }

  // Landing page blocks.
  var heads = document.querySelectorAll('.code .code-head');
  for (var h = 0; h < heads.length; h++) {
    var block = heads[h].parentNode;
    var pre = block.querySelector('pre');
    if (!pre) continue;
    var b1 = makeButton('Copy');
    b1.__text = pre.textContent;
    heads[h].appendChild(b1);
  }

  // Documentation pages: one button per <pre>, shown on hover.
  var docPres = document.querySelectorAll('.doc pre');
  for (var d = 0; d < docPres.length; d++) {
    var b2 = makeButton('Copy');
    b2.__text = docPres[d].textContent;
    docPres[d].appendChild(b2);
  }
})();