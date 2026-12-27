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
