const root = document.documentElement;
const toggle = document.querySelector('#theme');
const preview = document.querySelector('#preview');

function setTheme(light) {
  root.classList.toggle('light', light);
  const label = light ? toggle.dataset.dark : toggle.dataset.light;
  toggle.title = label;
  toggle.setAttribute('aria-label', label);
  if (preview) {
    const file = light ? 'images/queue-light.png' : 'images/queue-dark.png';
    preview.href = file;
    preview.querySelector('img').src = file;
  }
  try {
    sessionStorage.setItem('appearance', light ? 'light' : 'dark');
  } catch { /* Local previews can run without browser storage. */ }
}

let initial = false;
try { initial = sessionStorage.getItem('appearance') === 'light'; } catch {}
setTheme(initial);
toggle.addEventListener('click', () => setTheme(!root.classList.contains('light')));
toggle.hidden = false;

// Preserve position across language changes. The two guides have matching
// chapters but their translated paragraphs can differ in length.
const language = document.querySelector('.switches a[hreflang]');
const chapters = [...document.querySelectorAll('.prose h2')];
const isGuide = /\/guide(-pl)?\.html$/.test(location.pathname);
if (language && (preview || isGuide)) {
  const key = 'ewp-language-position';
  function chapterTop(index) {
    const heading = chapters[index];
    if (!heading) return document.body.scrollHeight;
    const inset = parseFloat(getComputedStyle(heading).scrollMarginTop) || 0;
    return heading.getBoundingClientRect().top + scrollY - inset;
  }
  language.addEventListener('click', event => {
    if (event.ctrlKey || event.shiftKey || event.altKey || event.metaKey || event.button) return;
    const index = chapters.findLastIndex((_, i) => chapterTop(i) <= scrollY + 1);
    const top = chapterTop(index);
    const fraction = index < 0 ? 0 : Math.max(0, scrollY - top) / Math.max(1, chapterTop(index + 1) - top);
    try {
      sessionStorage.setItem(key, JSON.stringify({
        to: new URL(language.href).pathname, y: scrollY, index, fraction
      }));
    } catch { /* The ordinary links work without storage. */ }
  });
  let position;
  try {
    position = JSON.parse(sessionStorage.getItem(key));
    sessionStorage.removeItem(key);
  } catch { /* Optional, per-tab navigation state. */ }
  if (position?.to === location.pathname && position.y > 0 && !location.hash) {
    window.addEventListener('pageshow', async () => {
      await document.fonts.ready;
      await new Promise(resolve => requestAnimationFrame(resolve));
      const { index, fraction, y } = position;
      const top = chapterTop(index);
      window.scrollTo(0, isGuide && chapters[index] ? top + fraction * (chapterTop(index + 1) - top) : y);
    }, { once: true });
  }
}
