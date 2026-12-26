const APP = {
  name: "Yeti Buddy", fetching: "Fetching his face", writing: "Putting his face on", done: "He should be blinking and looking around. With the USB socket at the top, he is the right way up.",
  cheer: () => pick("happy"),
  progress(bar, pct) { if (!bar.firstChild) bar.append(el("i")); bar.firstChild.style.width = pct + "%"; },
};
// clip, and the belly color the board uses for that mood (src/face.h)
const MOODS = { calm: "40 130 255", happy: "255 120 40", curious: "30 220 170", grumpy: "255 30 20", surprised: "190 70 255", sleepy: "20 40 140" };
function pick(m) {
  $("face").src = `clips/${m}.webp`; $("face").alt = `His ${m} face on the screen`; document.body.style.setProperty("--glow", `rgb(${MOODS[m]})`);
  document.querySelectorAll("#moods button").forEach(b => b.setAttribute("aria-pressed", b.dataset.m === m));
}
for (const m in MOODS) { const b = el("button", { type: "button", textContent: m[0].toUpperCase() + m.slice(1), onclick: () => pick(m) }); b.dataset.m = m; $("moods").append(b); }
pick("calm");
$("lights").onclick = () => { const dark = document.body.classList.toggle("dark"); $("lights").setAttribute("aria-pressed", dark); $("lights").textContent = dark ? "Lights on" : "Lights out"; };
{ // locks of fur along the edge of the snow
  let d = "M0 61V30"; for (let i = 0, x = 0; x < 1200; i++) { const w = 26 + i * 7 % 5 * 5, h = 4 + i * 11 % 7 * 3; d += `Q${x + w * .45} ${h - 6} ${x + w * .62} ${h}Q${x + w * .9} ${h + 12} ${x + w} 34`; x += w; }
  $("furpath").setAttribute("d", d + "V61Z");
}
{ const v = document.querySelector("#real video");                 // plays by itself only while on screen, and not for people who ask for less motion
  if (v && !matchMedia("(prefers-reduced-motion:reduce)").matches) new IntersectionObserver(e => e[0].isIntersecting ? v.play().catch(() => {}) : v.pause(), { threshold: .4 }).observe(v); }
