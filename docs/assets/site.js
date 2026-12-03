// =============================================================================
// Vrutti IDE -- the little that the site does.
//
// There is no framework here and there is no build step. The site has to work
// when it is opened from a disk and when it is served by the pages of GitHub.
// So: three small things, and the page works without any of them.
//
//   * the numbers count up when they come into sight,
//   * the bars of the suites fill when they come into sight,
//   * the navigation says where you are.
//
// Everything is quiet when the reader has asked for less movement.
// =============================================================================

(function () {
  'use strict';

  var reduced =
    window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;

  // -----------------------------------------------------------------------------
  // The numbers.
  // -----------------------------------------------------------------------------

  function countUp(el) {
    var target = parseFloat(el.getAttribute('data-count') || '0');
    var suffix = el.getAttribute('data-suffix') || '';
    var digits = (el.getAttribute('data-count') || '').indexOf('.') !== -1;
    var duration = 1100;

    if (reduced) {
      el.textContent = (digits ? target.toFixed(1) : String(target)) + suffix;
      return;
    }

    var start = null;
    function step(now) {
      if (start === null) start = now;
      var t = Math.min(1, (now - start) / duration);
      // A curve that starts fast and rests at the end.
      var eased = 1 - Math.pow(1 - t, 3);
      var value = target * eased;
      el.textContent = (digits ? value.toFixed(1) : String(Math.round(value))) + suffix;
      if (t < 1) requestAnimationFrame(step);
    }
    requestAnimationFrame(step);
  }

  // -----------------------------------------------------------------------------
  // The bars.
  // -----------------------------------------------------------------------------

  function fillBar(el) {
    var pct = parseFloat(el.getAttribute('data-pct') || '0');
    el.style.width = Math.max(1.5, Math.min(100, pct)) + '%';
  }

  // -----------------------------------------------------------------------------
  // The things that come in.
  // -----------------------------------------------------------------------------

  var seen = function () {
    if (!('IntersectionObserver' in window)) return null;
    return new IntersectionObserver(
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
  };

  var observer = seen();

  function watch(el) {
    if (observer) observer.observe(el);
    else {
      // No observer: show everything at once.
      if (el.hasAttribute('data-count')) countUp(el);
      else if (el.hasAttribute('data-pct')) fillBar(el);
      el.classList.add('is-in');
    }
  }

  var items = document.querySelectorAll('.reveal, [data-count], [data-pct]');
  for (var i = 0; i < items.length; i++) watch(items[i]);

  // -----------------------------------------------------------------------------
  // The navigation.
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
          var found = sections.filter(function (s) {
            return s.node === entry.target;
          })[0];
          if (!found) return;
          links.forEach(function (a) {
            a.classList.remove('is-active');
          });
          found.link.classList.add('is-active');
        });
      },
      { rootMargin: '-25% 0px -68% 0px' }
    );

    sections.forEach(function (s) {
      spy.observe(s.node);
    });
  }
})();
