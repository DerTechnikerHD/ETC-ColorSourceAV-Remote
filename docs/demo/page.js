import { DemoConsole } from "./console.js";
import { drawStage } from "./stage.js";

const $ = s => document.querySelector(s), $$ = s => [...document.querySelectorAll(s)];
const con = new DemoConsole();
let english = !(navigator.language || "de").toLowerCase().startsWith("de");
let ui = null, connected = false;   // verbunden: das Display hat die ersten Kanalwerte geholt

// ── Sprache: Seite und Display wechseln gemeinsam ───────────
function showLanguage() {
  con.english = english;
  const l = english ? "en" : "de";
  document.documentElement.lang = l;
  $$("[data-de]").forEach(e => e.innerHTML = e.dataset[l]);
  $$("[data-de-label]").forEach(e => e.setAttribute("aria-label", e.dataset[l + "Label"]));
  $$("[data-lang]").forEach(b => b.setAttribute("aria-pressed", b.dataset.lang === l));
}
$$("[data-lang]").forEach(b => b.onclick = () => {
  english = b.dataset.lang === "en";
  showLanguage();
  ui?._ui_language(+english);
});
showLanguage();

// ── Gesendete Befehle ───────────────────────────────────────
con.onCommand = path => {
  const li = document.createElement("li");
  li.textContent = path;
  $("#log").prepend(li);
  while ($("#log").children.length > 6) $("#log").lastChild.remove();
};

// ── Display ─────────────────────────────────────────────────
const display = $("#display"), pixels = display.getContext("2d");
let finger = null;
function touch(e, down) {
  const r = display.getBoundingClientRect();
  ui?._ui_touch((e.clientX - r.left) / r.width * 800, (e.clientY - r.top) / r.height * 480, +down);
}
display.addEventListener("pointerdown", e => {
  if (finger !== null || e.button) return;
  finger = e.pointerId; display.setPointerCapture(finger); touch(e, true); e.preventDefault();
});
display.addEventListener("pointermove", e => { if (e.pointerId === finger) touch(e, true); });
for (const t of ["pointerup", "pointercancel"])
  display.addEventListener(t, e => { if (e.pointerId === finger) { finger = null; touch(e, false); } });

// ── Vier Tasten, Beschriftung folgt den Einstellungen am Display ──
const keys = Array.from({ length: 4 }, (_, i) => {
  const b = document.createElement("button");
  b.type = "button";
  b.innerHTML = "<span></span><i></i>";
  let timer = 0, long = false;
  b.addEventListener("pointerdown", () => { long = false; timer = setTimeout(() => { long = true; ui?._ui_button(i, 1); }, 800); });
  for (const t of ["pointerup", "pointerleave", "pointercancel"]) b.addEventListener(t, () => clearTimeout(timer));
  b.addEventListener("click", () => { if (!long) ui?._ui_button(i, 0); long = false; });
  b.addEventListener("contextmenu", e => e.preventDefault());
  $("#keys").append(b);
  return b;
});

// ── Drehregler: 24 Rasten je Umdrehung, zwei Impulse je Raste ──
$$(".wheel").forEach(w => {
  const axis = +w.dataset.axis, name = ["pan", "tilt"][axis];
  let angle = 0, rest = 0, last = null, id = null;
  const turn = deg => {
    angle += deg; rest += deg;
    w.style.setProperty("--a", angle + "deg");
    const n = Math.trunc(rest / 7.5);
    if (n) { rest -= n * 7.5; ui?._ui_encoder(axis, n); }
  };
  const at = e => {
    const r = w.getBoundingClientRect(), x = e.clientX - r.left - r.width / 2, y = e.clientY - r.top - r.height / 2;
    return Math.hypot(x, y) < r.width * .1 ? null : Math.atan2(y, x) * 180 / Math.PI;
  };
  w.addEventListener("pointerdown", e => { if (id !== null) return; id = e.pointerId; w.setPointerCapture(id); last = at(e); w.focus({ focusVisible: false }); e.preventDefault(); });
  w.addEventListener("pointermove", e => {
    if (e.pointerId !== id) return;
    const now = at(e);
    if (now !== null && last !== null) turn((now - last + 540) % 360 - 180);
    last = now;
  });
  for (const t of ["pointerup", "pointercancel"]) w.addEventListener(t, e => { if (e.pointerId === id) id = null; });
  w.addEventListener("wheel", e => { e.preventDefault(); turn(e.deltaY < 0 ? 15 : -15); }, { passive: false });
  w.addEventListener("keydown", e => {
    const d = { ArrowUp: 15, ArrowRight: 15, ArrowDown: -15, ArrowLeft: -15 }[e.key];
    if (d) { e.preventDefault(); turn(d); }
  });
  w.sync = () => w.setAttribute("aria-valuenow", Math.round((con.channels.find(c => c.selected && c.moves)?.[name] ?? 0) * 100));
});

// ── Fader ───────────────────────────────────────────────────
const fader = $("#fader");
let level = 70, sliding = null;
// Motorfader: fährt von selbst auf den Wert der Konsole
const motor = v => { if (sliding === null) slide(v, false); };
function slide(v, send = true) {
  level = Math.max(0, Math.min(100, Math.round(v)));
  fader.style.setProperty("--v", level / 100);
  fader.setAttribute("aria-valuenow", level);
  if (send) ui?._ui_fader(level);
}
const fromPointer = e => { const r = fader.getBoundingClientRect(), m = 20; slide((r.bottom - m - e.clientY) / (r.height - 2 * m) * 100); };
fader.addEventListener("pointerdown", e => { if (sliding !== null) return; sliding = e.pointerId; fader.classList.add("held"); fader.setPointerCapture(sliding); fader.focus({ focusVisible: false }); fromPointer(e); e.preventDefault(); });
fader.addEventListener("pointermove", e => { if (e.pointerId === sliding) fromPointer(e); });
for (const t of ["pointerup", "pointercancel"]) fader.addEventListener(t, e => { if (e.pointerId === sliding) { sliding = null; fader.classList.remove("held"); } });
fader.addEventListener("keydown", e => {
  const d = { ArrowUp: 5, ArrowRight: 5, PageUp: 20, ArrowDown: -5, ArrowLeft: -5, PageDown: -20, Home: -100, End: 100 }[e.key];
  if (d) { e.preventDefault(); slide(level + d); }
});
slide(70, false);

// ── Ablauf ──────────────────────────────────────────────────
const stage = $("#stage"), calm = matchMedia("(prefers-reduced-motion: reduce)");
let before = performance.now(), dim = 1, image = null, slow = 0;
function frame(now) {
  const dt = Math.min(.1, (now - before) / 1000);
  before = now;
  con.step(calm.matches ? 10 : dt);
  const goal = con.flags.blackout ? 0 : 1;
  dim = calm.matches ? goal : dim + (goal - dim) * Math.min(1, dt * 14);
  if (ui) {
    ui._ui_tick();
    if (ui._ui_changed()) {
      const p = ui._ui_pixels();
      image ??= new ImageData(new Uint8ClampedArray(ui.HEAPU8.buffer, p, 800 * 480 * 4), 800, 480);
      pixels.putImageData(image, 0, 0);
      if (connected) $("#loading").hidden = true;
    }
    if ((slow += dt) > .25) {
      slow = 0;
      keys.forEach((b, i) => { const t = ui.UTF8ToString(ui._ui_button_label(i)).replace("Kanalauswahl", "Kanal\u00adauswahl"); if (b.firstChild.textContent !== t) b.firstChild.textContent = t; });
      $$(".wheel").forEach(w => w.sync());
      const t = ui._ui_fader_target();
      $("#fader-label").textContent = t === 1 ? "DIM" : t === 2 ? (english ? "HUE" : "FARBE") : t > 10 ? "PB " + (t - 10) : english ? "OFF" : "AUS";
      // Sprache kann auch am Display umgeschaltet werden
      if ($("#loading").hidden && !!ui._ui_is_english() !== english) { english = !english; showLanguage(); }
    }
  }
  drawStage(stage, con, dim);
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);

createDisplay({ console: path => { connected ||= path.endsWith("/get/channels"); return con.request(path); }, motor }).then(m => { m._ui_start(+english); ui = m; }).catch(e => {
  console.error(e);
  $("#loading").textContent = english ? "The interface could not be loaded. Please use a current browser." : "Die Oberfläche ließ sich nicht laden. Bitte einen aktuellen Browser verwenden.";
});
