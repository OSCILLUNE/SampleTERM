(() => {
  const button = document.getElementById("terminal-motion");
  const demo = document.getElementById("terminal-demo");
  if (!button || !demo) return;
  const still = demo.getAttribute("src");
  const motion = window.matchMedia("(prefers-reduced-motion: reduce)");
  let playing = false;
  function setPlaying(want) {
    playing = want;
    demo.src = want ? "assets/terminal-loop.gif" : still;
    button.textContent = want ? "Stop animation" : "Play animation";
  }
  button.hidden = false;
  button.addEventListener("click", () => {
    observer?.disconnect();
    setPlaying(!playing);
  });
  const observer = "IntersectionObserver" in window
    ? new IntersectionObserver((entries) => {
        if (entries.some((entry) => entry.isIntersecting)) {
          observer.disconnect();
          if (!motion.matches) setPlaying(true);
        }
      }, { threshold: 0.1 })
    : null;
  if (observer) observer.observe(demo);
  else if (!motion.matches) setPlaying(true);
  motion.addEventListener?.("change", (event) => {
    if (event.matches && playing) setPlaying(false);
  });
})();
