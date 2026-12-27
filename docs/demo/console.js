// Nachgestellte ColorSource AV: beantwortet dieselben Pfade wie die echte Konsole, nur im Browser.
const MODELS = ["ColorSource Spot", "ColorSource PAR", "ColorSource Linear", "Beam 230"];

const CUES = [
  ["Einlass", "Doors open", i => [35, 35, .45]],
  ["Begrüßung", "Welcome", i => [i > 15 ? 85 : 15, 38, .25]],
  ["Bühne warm", "Warm stage", i => [70, 25 + i % 3 * 8, .75]],
  ["Solo links", "Solo left", i => [i % 8 < 2 ? 100 : 6, i % 8 < 2 ? 42 : 225, i % 8 < 2 ? .2 : .9]],
  ["Gegenlicht blau", "Blue backlight", i => [i < 8 ? 95 : 12, 222, .9]],
  ["Übergang", "Transition", i => [30, 265 + i % 8 * 8, .8]],
  ["Finale", "Finale", i => [100, i * 47 % 360, .85]],
  ["Applaus", "Applause", i => [90, 45, .3]],
  ["Saallicht", "House lights", i => [50, 40, .12]],
];
const PLAYBACKS = [
  ["Publikum", "Audience", i => i > 15 ? [80, 40, .3] : null],
  ["Bühne warm", "Warm stage", i => i < 16 ? [75, 30, .7] : null],
  ["Bühne kalt", "Cold stage", i => i < 16 ? [75, 205, .6] : null],
  ["Solo", "Solo", i => i % 8 === 3 || i % 8 === 4 ? [100, 42, .15] : null],
  ["Rückwand", "Back wall", i => i < 8 ? [90, 290, .9] : null],
  ["Effekt", "Effect", i => i % 2 ? [90, 340, .9] : [90, 180, .9]],
];

export function hsv(h, s) {
  const f = n => { const k = (n + h / 60) % 6; return Math.round(255 * (1 - s * Math.max(0, Math.min(k, 4 - k, 1)))); };
  return [f(5), f(3), f(1)];
}

export class DemoConsole {
  english = false;
  onCommand = () => {};
  flags = { blackout: false, audiomute: false, videooff: false, mediapause: false, ind1: false, ind2: false };
  page = 1;
  cue = 2;
  paused = false;
  cues = CUES.map(([de, en, look]) => ({ de, en, look }));
  playbacks = PLAYBACKS.map(([de, en, look]) => ({ de, en, look, level: 0, goal: 0 }));
  channels = Array.from({ length: 24 }, (_, i) => {
    const [level, h, s] = CUES[2][2](i);
    const rgb = hsv(h, s);
    return { level, rgb, from: { level, rgb }, to: { level, rgb }, t: 1, selected: i === 3, pan: 0, tilt: 0,
             model: MODELS[i % 4], moves: i % 4 === 3, x: .05 + (i % 8) * .128, y: .1 + Math.floor(i / 8) * .38 };
  });

  /** Überblendungen weiterrechnen, dt in Sekunden */
  step(dt) {
    for (const p of this.playbacks) p.level = Math.max(0, Math.min(1, p.level + Math.max(-dt, Math.min(dt, p.goal - p.level))));
    if (this.paused) return;
    for (const c of this.channels) if (c.t < 1) {
      c.t = Math.min(1, c.t + dt / 2.5);
      c.level = c.from.level + (c.to.level - c.from.level) * c.t;
      c.rgb = c.from.rgb.map((v, k) => v + (c.to.rgb[k] - v) * c.t);
    }
  }

  /** Was der Scheinwerfer wirklich abgibt: der jeweils hellste Wert gewinnt */
  output(i) {
    const c = this.channels[i];
    let level = c.level, rgb = c.rgb;
    for (const p of this.playbacks) {
      const look = p.level > 0 && p.look(i);
      if (look && look[0] * p.level > level) { level = look[0] * p.level; rgb = hsv(look[1], look[2]); }
    }
    return { level: Math.round(level), rgb: rgb.map(Math.round) };
  }

  goTo(n) {
    this.cue = Math.max(0, Math.min(this.cues.length - 1, n));
    this.paused = false;
    this.channels.forEach((c, i) => {
      const [level, h, s] = this.cues[this.cue].look(i);
      c.from = { level: c.level, rgb: c.rgb };
      c.to = { level, rgb: hsv(h, s) };
      c.t = 0;
    });
  }

  /** Antwort als JSON-Text */
  request(path) {
    const p = path.replace(/^\/+/, "").split("/");
    if (p[1] === "get") return JSON.stringify(this.data(p[2]));
    this.onCommand("/" + p.join("/"));
    this.command(p);
    return "{}";
  }

  command([, group, a, b, c]) {
    const chosen = this.channels.filter(x => x.selected);
    if (group === "chan") {
      const ch = this.channels[b - 1];
      if (a === "select") this.channels.forEach(x => x.selected = x === ch);
      else if (a === "at") for (const x of chosen) { x.level = Math.max(0, Math.min(100, +b)); x.t = 1; }
    } else if (group === "param") {
      for (const x of chosen) if (x.moves) x[a] = Math.max(-1, Math.min(1, x[a] + c / 40));
    } else if (group === "key") {
      if (a in this.flags) this.flags[a] = !this.flags[a];
      else if (a === "clearselection") this.channels.forEach(x => x.selected = false);
      else if (a === "clearchannels") this.channels.forEach(x => { x.level = 0; x.t = 1; });
      else if (a === "clearall") {
        this.channels.forEach(x => { x.level = 0; x.t = 1; x.selected = false; });
        this.playbacks.forEach(x => x.goal = 0);
      }
      else if (a === "recordnextcue") {
        const look = this.channels.map((_, i) => this.output(i));
        const n = this.cues.length + 1;
        this.cues.push({ de: "Gespeichert " + n, en: "Recorded " + n, look: i => {
          const [r, g, bl] = look[i].rgb, max = Math.max(r, g, bl, 1), d = max - Math.min(r, g, bl);
          const h = !d ? 0 : max === r ? (g - bl) / d * 60 : max === g ? 120 + (bl - r) / d * 60 : 240 + (r - g) / d * 60;
          return [look[i].level, (h + 360) % 360, d / max];
        } });
      }
    } else if (group === "playback") {
      if (a === "go") this.paused ? this.paused = false : this.goTo(this.cue + 1);
      else if (a === "goback") this.goTo(this.cue - 1);
      else if (a === "pause") this.paused = !this.paused;
      else if (this.page === 1 && this.playbacks[a - 1]) {
        const pb = this.playbacks[a - 1];
        // execute startet am Pult nur Farbe, Position usw. Die Demo zeigt beides mit dem Pegel.
        if (b === "activate") pb.goal = pb.goal > 0 ? 0 : 1;
        else if (b === "level") pb.level = pb.goal = Math.max(0, Math.min(1, +c));
      }
    } else if (group === "color" && a === "hs") {
      for (const x of chosen) { x.rgb = hsv(+b, c / 100); x.t = 1; }
    } else if (group === "playbacks") this.page = Math.max(1, Math.min(4, this.page + +b));
  }

  data(what) {
    const name = x => this.english ? x.en : x.de, f = this.flags;
    switch (what) {
      case "status": return {
        fileName: this.english ? "Spring concert (demo)" : "Frühlingskonzert (Demo)", activeCue: `${this.cue + 1}`,
        pendingCue: this.cue + 1 < this.cues.length ? `${this.cue + 2}` : "", blackout: f.blackout, audioMuted: f.audiomute,
        videoOff: f.videooff, mediaPaused: f.mediapause, ind1: f.ind1, ind2: f.ind2 };
      case "channels": return { channels: this.channels.map((c, i) => {
        const { level, rgb: [r, g, b] } = this.output(i);
        return { channel: i, level, r, g, b, selected: c.selected };
      }) };
      case "patch": return { devices: this.channels.map((c, i) => ({
        channel: i, dmx: 1 + i * 16, space: 1, footprint: c.moves ? 16 : 5,
        manufacturer: c.moves ? "Demo" : "ETC", model: c.model })),
        // Bühnenraster wie am Pult: 8 Zeilen, 16 Spalten, -1 ist leer
        topo: Array.from({ length: 128 }, (_, k) => {
          const col = k % 16, row = k >> 4, i = row / 2 * 8 + col / 2;
          return { channel: col % 2 || row % 2 || i >= this.channels.length ? -1 : i };
        }) };
      case "playbacks": return { playbackPage: this.page, playbacks: Array.from({ length: 10 }, (_, i) => {
        const p = this.page === 1 && this.playbacks[i];
        return { level: p ? Math.round(p.level * 255) : 0, contentFlags: p ? 7 : 0, contentType: p ? "Mem" : "", text: p ? name(p) : "" };
      }) };
      case "cueList": return { steps: this.cues.map((c, i) => ({ cue: (i + 1) * 10, text: name(c), upTime: 25, downTime: 25, waitTime: 0 })) };
    }
    return {};
  }
}
