"use strict";
const $ = id => document.getElementById(id);
const el = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
// A drawing of the S3 Mini Pro, to scale (viewBox units are 0.1 mm), with a real screen area and three real buttons.
// makeBoard(element, { pcb, line, metal, onButton(i, down), onTilt(x, y) }) returns the screen element.
function makeBoard(host, o) {
  const line = o.line || "#1b1b1f", S = `stroke="${line}" stroke-width="3" stroke-linejoin="round"`, gold = o.gold || "#e7bd62";
  let pads = "";
  for (let i = 0; i < 8; i++) for (const x of [14, 240]) pads += `<circle cx="${x}" cy="${77 + i * 25.4}" r="6" fill="${gold}" stroke="${line}" stroke-width="2"/>`;
  host.classList.add("board");
  host.innerHTML = `<svg viewBox="-2 -2 258 358" aria-hidden="true"><path d="M82 341v11h90v-11z" fill="#b9bcc4" ${S}/><rect x="6" y="290" width="16" height="30" rx="4" fill="#77757e" ${S}/>
    <path d="M40 0H214A40 40 0 0 1 254 40V333A10 10 0 0 1 244 343H29A10 10 0 0 1 19 333V276L0 267V40A40 40 0 0 1 40 0Z" fill="${o.pcb || "#fff"}" ${S}/>
    <circle cx="27" cy="35" r="9" fill="${o.hole || "#ccc"}" ${S}/><circle cx="227" cy="35" r="9" fill="${o.hole || "#ccc"}" ${S}/><rect class="led" x="180" y="12" width="22" height="18" rx="4" fill="#fff" ${S}/>${pads}
    <rect x="38" y="52" width="178" height="206" rx="8" fill="#101014"/></svg><div class="screen"></div>`;
  ["Left", "Middle", "Right"].forEach((name, i) => {
    const b = document.createElement("button"); b.type = "button"; b.className = "key k" + i; b.setAttribute("aria-label", `${name} button on the board`);
    if (!o.onButton) { b.tabIndex = -1; b.disabled = true; }
    else {
      const go = down => e => { if (down && e.pointerId !== undefined) b.setPointerCapture(e.pointerId); if (b.classList.toggle("down", down) !== down) return; o.onButton(i, down); };
      b.onpointerdown = go(true); b.onpointerup = b.onpointercancel = go(false);
      b.onkeydown = e => { if ((e.key === " " || e.key === "Enter") && !e.repeat) { e.preventDefault(); go(true)(e); } };
      b.onkeyup = e => { if (e.key === " " || e.key === "Enter") go(false)(e); };
    }
    host.append(b);
  });
  if (o.onTilt) {
    const area = o.area || host;
    const lean = (x, y) => { host.style.transform = `perspective(900px) rotateY(${x * 24}deg) rotateX(${-y * 24}deg)`; o.onTilt(x, y); };
    area.addEventListener("pointermove", e => {
      const r = area.getBoundingClientRect(), c = v => Math.max(-1, Math.min(1, v));
      lean(c((e.clientX - r.left) / r.width * 2 - 1), c((e.clientY - r.top) / r.height * 2 - 1));
    });
    area.addEventListener("pointerleave", () => lean(0, 0));
  }
  return host.querySelector(".screen");
}
