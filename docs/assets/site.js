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
