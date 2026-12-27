// Blick auf die Bühne: zeigt, was die Befehle der Fernbedienung bewirken.
export function drawStage(canvas, con, dim) {
  const ratio = Math.min(devicePixelRatio || 1, 2), W = canvas.clientWidth, H = canvas.clientHeight;
  if (!W || !H) return;
  if (canvas.width !== Math.round(W * ratio) || canvas.height !== Math.round(H * ratio)) {
    canvas.width = Math.round(W * ratio); canvas.height = Math.round(H * ratio);
  }
  const g = canvas.getContext("2d");
  g.setTransform(ratio, 0, 0, ratio, 0, 0);
  g.globalCompositeOperation = "source-over";
  g.fillStyle = "#0b0c0f"; g.fillRect(0, 0, W, H);
  const horizon = H * .64;
  const floor = g.createLinearGradient(0, horizon, 0, H);
  floor.addColorStop(0, "#111318"); floor.addColorStop(1, "#1b1e24");
  g.fillStyle = floor; g.fillRect(0, horizon, W, H - horizon);

  // Drei Traversen: hinten klein und tief, vorne groß und hoch
  const place = c => {
    const depth = (c.y - .1) / .76, k = .74 + depth * .26;
    return { k, x: W / 2 + (c.x - .498) * W * .98 * k, y: H * (.2 - depth * .13), floor: H * (.7 + depth * .19) };
  };
  g.strokeStyle = "#2f343c";
  for (const i of [0, 8, 16]) {
    const a = place(con.channels[i]), b = place(con.channels[i + 7]);
    g.lineWidth = 3 * a.k;
    g.beginPath(); g.moveTo(a.x - W * .04, a.y - 5); g.lineTo(b.x + W * .04, b.y - 5); g.stroke();
  }

  g.globalCompositeOperation = "lighter";
  con.channels.forEach((c, i) => {
    const o = con.output(i), v = o.level / 100 * dim;
    if (v < .005) return;
    const p = place(c), rgb = o.rgb.join(",");
    const tx = p.x + (c.moves ? c.pan * W * .4 : 0), ty = Math.min(H * .97, Math.max(horizon + 4, p.floor + (c.moves ? c.tilt * H * .22 : 0)));
    const r = W * (c.moves ? .028 : .06) * p.k;
    const beam = g.createLinearGradient(p.x, p.y, tx, ty);
    beam.addColorStop(0, `rgba(${rgb},${v * (c.moves ? .6 : .26)})`);
    beam.addColorStop(1, `rgba(${rgb},${v * (c.moves ? .14 : .03)})`);
    g.fillStyle = beam;
    g.beginPath(); g.moveTo(p.x - 2, p.y); g.lineTo(p.x + 2, p.y); g.lineTo(tx + r, ty); g.lineTo(tx - r, ty); g.fill();
    g.save(); g.translate(tx, ty); g.scale(1, .3);
    const spot = g.createRadialGradient(0, 0, 0, 0, 0, r * 1.25);
    spot.addColorStop(0, `rgba(${rgb},${v * (c.moves ? .8 : .4)})`); spot.addColorStop(1, `rgba(${rgb},0)`);
    g.fillStyle = spot; g.beginPath(); g.arc(0, 0, r * 1.25, 0, 7); g.fill(); g.restore();
  });

  g.globalCompositeOperation = "source-over";
  g.textAlign = "center"; g.font = "600 12px Montserrat, sans-serif";
  con.channels.forEach((c, i) => {
    const p = place(c), s = 5 * p.k, o = con.output(i);
    g.fillStyle = o.level * dim > 3 ? `rgb(${o.rgb.join(",")})` : "#363c45";
    g.beginPath(); g.arc(p.x, p.y, s, 0, 7); g.fill();
    if (!c.selected) return;
    g.strokeStyle = g.fillStyle = "#ffb21a"; g.lineWidth = 2;
    g.beginPath(); g.arc(p.x, p.y, s + 4, 0, 7); g.stroke();
    g.lineWidth = 4; g.strokeStyle = "#0b0c0f"; g.strokeText(i + 1, p.x, p.y + s + 19); g.fillText(i + 1, p.x, p.y + s + 19);
  });
}
