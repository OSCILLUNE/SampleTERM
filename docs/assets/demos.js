'use strict';
const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)');
for (const card of document.querySelectorAll('.demo-card')) {
  const img = card.querySelector('img');
  const link = card.querySelector('a');
  const title = card.querySelector('figcaption').textContent;
  const poster = img.getAttribute('src');
  const button = document.createElement('button');
  button.type = 'button';
  let playing = false, manuallySet = false;
  function setPlayback(want) {
    playing = want;
    img.setAttribute('src', want ? link.getAttribute('href') : poster);
    button.textContent = want ? 'Pause' : 'Play';
    button.setAttribute('aria-label', button.textContent + ' ' + title);
  }
  button.addEventListener('click', () => { manuallySet = true; setPlayback(!playing); });
  reducedMotion.addEventListener('change', event => { if (!manuallySet || event.matches) setPlayback(!event.matches); });
  setPlayback(!reducedMotion.matches);
  link.before(button);
}
