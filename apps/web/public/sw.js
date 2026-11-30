// Offline: the app's own files are cached on install and served from the network when it is
// there, from the cache when it is not. Courses and the record live in IndexedDB, not here.
const CACHE = 'omalearn-2';
const FILES = [
  './', 'index.html', 'style.css', 'manifest.webmanifest', 'icon.svg', 'omalearn.js', 'omalearn.wasm',
  'js/main.js', 'js/core.js', 'js/session.js', 'js/store.js', 'js/screens.js', 'js/item.js', 'js/graph.js',
  'js/text.js', 'js/courses.js', 'js/dom.js', 'js/i18n.js', 'i18n/en.json', 'i18n/nb.json',
  'vendor/marked/marked.esm.js', 'vendor/katex/katex.min.js', 'vendor/katex/katex.min.css',
];
const FONTS = ['KaTeX_AMS-Regular', 'KaTeX_Caligraphic-Bold', 'KaTeX_Caligraphic-Regular', 'KaTeX_Fraktur-Bold', 'KaTeX_Fraktur-Regular', 'KaTeX_Main-BoldItalic', 'KaTeX_Main-Bold', 'KaTeX_Main-Italic', 'KaTeX_Main-Regular', 'KaTeX_Math-BoldItalic', 'KaTeX_Math-Italic', 'KaTeX_SansSerif-Bold', 'KaTeX_SansSerif-Italic', 'KaTeX_SansSerif-Regular', 'KaTeX_Script-Regular', 'KaTeX_Size1-Regular', 'KaTeX_Size2-Regular', 'KaTeX_Size3-Regular', 'KaTeX_Size4-Regular', 'KaTeX_Typewriter-Regular'];
FILES.push(...FONTS.map((f) => `vendor/katex/fonts/${f}.woff2`));

self.addEventListener('install', (e) => {
  e.waitUntil(caches.open(CACHE).then((c) => c.addAll(FILES)).then(() => self.skipWaiting()));
});

self.addEventListener('activate', (e) => {
  e.waitUntil(
    caches.keys().then((keys) => Promise.all(keys.filter((k) => k !== CACHE).map((k) => caches.delete(k))))
      .then(() => self.clients.claim()),
  );
});

self.addEventListener('fetch', (e) => {
  const url = new URL(e.request.url);
  if (e.request.method !== 'GET' || url.origin !== location.origin) return;
  e.respondWith(
    fetch(e.request)
      .then((res) => {
        if (res.ok) {
          const copy = res.clone();
          caches.open(CACHE).then((c) => c.put(e.request, copy));
        }
        return res;
      })
      .catch(() => caches.match(e.request, { ignoreSearch: true })),
  );
});
