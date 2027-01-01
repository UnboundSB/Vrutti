// =============================================================================
// Vrutti IDE -- site behavior.
//
// Plain JavaScript, no dependencies. Everything here degrades gracefully:
// if this file does not run, the page still reads perfectly.
//
//   * scroll reveals and staggered entrances,
//   * animated counters and test-suite bars,
//   * scroll progress line and the compact navigation state,
//   * a light pointer tilt (and glare) on the editor window,
//   * scrollspy for the navigation,
//   * the latest release, fetched from GitHub and wired into every download link
//     (with the current release baked into the markup as the fallback),
//   * copy buttons on code blocks.
//
// All motion respects the reader's reduced-motion preference.
// =============================================================================

(function () {
  'use strict';

  var reduced =
    window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;

  // -----------------------------------------------------------------------------
  // Animated counters.
  // -----------------------------------------------------------------------------

  function countUp(el) {
    var raw = el.getAttribute('data-count') || '0';
    var target = parseFloat(raw);
    var suffix = el.getAttribute('data-suffix') || '';
    var digits = raw.indexOf('.') !== -1;
    var duration = 1100;

    if (reduced) {
      el.textContent = (digits ? target.toFixed(1) : String(target)) + suffix;
      return;
    }

    var start = null;
    function step(now) {
      if (start === null) start = now;
      var t = Math.min(1, (now - start) / duration);
      var eased = 1 - Math.pow(1 - t, 3);
      var value = target * eased;
      el.textContent = (digits ? value.toFixed(1) : String(Math.round(value))) + suffix;
      if (t < 1) requestAnimationFrame(step);
    }
    requestAnimationFrame(step);
  }

  function fillBar(el) {
    var pct = parseFloat(el.getAttribute('data-pct') || '0');
    el.style.width = Math.max(1.5, Math.min(100, pct)) + '%';
  }

  // -----------------------------------------------------------------------------
  // Scroll reveals.
  // -----------------------------------------------------------------------------

  var observer = null;
  if ('IntersectionObserver' in window) {
    observer = new IntersectionObserver(
      function (entries) {
        entries.forEach(function (entry) {
          if (!entry.isIntersecting) return;
          var el = entry.target;
          if (el.hasAttribute('data-count')) countUp(el);
          else if (el.hasAttribute('data-pct')) fillBar(el);
          el.classList.add('is-in');
          observer.unobserve(el);
        });
      },
      { threshold: 0.25, rootMargin: '0px 0px -8% 0px' }
    );
  }

  function watch(el) {
    if (observer) observer.observe(el);
    else {
      if (el.hasAttribute('data-count')) countUp(el);
      else if (el.hasAttribute('data-pct')) fillBar(el);
      el.classList.add('is-in');
    }
  }

  var items = document.querySelectorAll('.reveal, [data-count], [data-pct], [data-stagger]');
  for (var i = 0; i < items.length; i++) {
    if (items[i].hasAttribute('data-stagger') && items[i].children.length > 0) {
      var children = items[i].children;
      for (var j = 0; j < children.length; j++) {
        children[j].style.setProperty('--d', Math.min(j * 60, 480) + 'ms');
      }
    }
    watch(items[i]);
  }

  // -----------------------------------------------------------------------------
  // Scroll progress line and the compact navigation state.
  // -----------------------------------------------------------------------------

  var bar = document.querySelector('.progress span');
  var nav = document.querySelector('.nav');
  var ticking = false;

  function onScroll() {
    if (ticking) return;
    ticking = true;
    requestAnimationFrame(function () {
      ticking = false;
      var doc = document.documentElement;
      var all = doc.scrollHeight - window.innerHeight;
      var done = all > 0 ? window.pageYOffset / all : 0;
      if (bar) bar.style.width = (done * 100).toFixed(2) + '%';
      if (nav) nav.classList.toggle('is-scrolled', window.pageYOffset > 8);
    });
  }

  window.addEventListener('scroll', onScroll, { passive: true });
  onScroll();

  // -----------------------------------------------------------------------------
  // Pointer tilt and glare on the editor window.
  //
  // The target angles are set on pointermove; a requestAnimationFrame loop
  // eases the current angles toward them, so the motion reads as weight
  // rather than as a raw transform.
  // -----------------------------------------------------------------------------

  var mock = document.querySelector('.mock');
  if (mock && !reduced && window.matchMedia('(hover: hover)').matches) {
    var targetX = 0, targetY = 0;   // where the tilt wants to go
    var curX = 0, curY = 0;         // where the tilt is now
    var rafId = null;

    function settle() {
      curX += (targetX - curX) * 0.12;
      curY += (targetY - curY) * 0.12;
      mock.style.transform =
        'perspective(1200px) rotateY(' + curX.toFixed(3) + 'deg) rotateX(' +
        (-curY).toFixed(3) + 'deg)';
      if (Math.abs(targetX - curX) < 0.005 && Math.abs(targetY - curY) < 0.005) {
        curX = targetX;
        curY = targetY;
        rafId = null;
        return;
      }
      rafId = requestAnimationFrame(settle);
    }

    function kick() {
      if (rafId === null) rafId = requestAnimationFrame(settle);
    }

    mock.addEventListener('pointermove', function (e) {
      var box = mock.getBoundingClientRect();
      var px = (e.clientX - box.left) / box.width;
      var py = (e.clientY - box.top) / box.height;
      targetX = (px - 0.5) * 5;
      targetY = (py - 0.5) * 5;
      mock.style.setProperty('--mx', (px * 100).toFixed(1) + '%');
      mock.style.setProperty('--my', (py * 100).toFixed(1) + '%');
      kick();
    });

    mock.addEventListener('pointerleave', function () {
      targetX = 0;
      targetY = 0;
      kick();
    });
  }

  // -----------------------------------------------------------------------------
  // Pointer-tracked light on the bento cells.
  //
  // Each cell carries a radial highlight positioned by --mx/--my, so the
  // surface reads as lit from where the cursor is.
  // -----------------------------------------------------------------------------

  if (!reduced && window.matchMedia('(hover: hover)').matches) {
    var cells = document.querySelectorAll('.b-cell');
    for (var c = 0; c < cells.length; c++) {
      cells[c].addEventListener('pointermove', function (e) {
        var box = this.getBoundingClientRect();
        this.style.setProperty('--mx', ((e.clientX - box.left) / box.width * 100).toFixed(1) + '%');
        this.style.setProperty('--my', ((e.clientY - box.top) / box.height * 100).toFixed(1) + '%');
      });
    }
  }

  // -----------------------------------------------------------------------------
  // Scrollspy for the navigation.
  // -----------------------------------------------------------------------------

  var links = Array.prototype.slice.call(document.querySelectorAll('.nav-links a'));
  var sections = links
    .map(function (a) {
      var id = a.getAttribute('href');
      if (!id || id.charAt(0) !== '#') return null;
      return { link: a, node: document.getElementById(id.slice(1)) };
    })
    .filter(function (x) {
      return x && x.node;
    });

  if (sections.length && 'IntersectionObserver' in window) {
    var spy = new IntersectionObserver(
      function (entries) {
        entries.forEach(function (entry) {
          if (!entry.isIntersecting) return;
          var found = null;
          for (var s = 0; s < sections.length; s++) {
            if (sections[s].node === entry.target) { found = sections[s]; break; }
          }
          if (!found) return;
          links.forEach(function (a) { a.classList.remove('is-active'); });
          found.link.classList.add('is-active');
        });
      },
      { rootMargin: '-25% 0px -68% 0px' }
    );

    sections.forEach(function (s) { spy.observe(s.node); });
  }

  // -----------------------------------------------------------------------------
  // Latest release.
  //
  // The page ships with the current release baked into every [data-release]
  // slot, so it is correct before this script runs and without JavaScript. When
  // the network answers, the latest published release on GitHub is fetched and
  // the slots are rewritten: the nav Download button, the hero and download
  // calls to action, the version, the codename and date, the installer name and
  // size, the source archive, the release notes link and the footer. Any
  // failure leaves the baked values in place.
  // -----------------------------------------------------------------------------

  (function () {
    if (!window.fetch) return;

    var API =
      'https://api.github.com/repos/UnboundSB/Vrutti/releases?per_page=20';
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
      // detected and its notes carry a SHA-256, use it; otherwise say where
      // the checksum for that build is published instead of showing a stale one.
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

    // Newest non-draft release wins, ranked by the version in its tag, name
    // or installer asset -- so a prerelease flag or an out-of-order publish
    // date cannot steer the page to an older build.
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
  //
  // The landing page marks each block with a .code-head; documentation pages
  // use plain <pre>. The button is added here so the markup stays clean, and
  // a clipboard fallback covers pages opened straight from disk.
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
