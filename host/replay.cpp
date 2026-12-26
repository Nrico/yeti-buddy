// Runs a recording of the motion sensor through the yeti's own code: host/replay.sh <recording> [taught]
// Lines are x,y,z at +-2 g (16384 per g); lines like #knock1,0,123 say what was done from there on.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>
#include "../src/bumps.h"
using namespace bumps;
int main(int c, char** v) {
  FILE* f = fopen(v[1], "r"); if (!f) return 1; std::string mode = c > 2 ? v[2] : ""; float scale = c > 3 ? atof(v[3]) : 1;
  char l[200]; std::string seg = "-"; std::vector<std::pair<uint32_t, std::string>> segs; std::vector<Bump> all; Finder fd; fd.scale = scale; Bump b; uint32_t n = 0; int x, y, z;
  Model m = FIRST; std::vector<std::string> said; Listener ls;
  auto where = [&](uint32_t at) { std::string s = "-"; for (auto& p : segs) if (p.first <= at + 5) s = p.second; return s; };
  std::vector<int> xs, ys, zs;
  while (fgets(l, 200, f)) { if (l[0] == '#') { char w[40]; int q; if (sscanf(l, "#%39[^,],%d", w, &q) == 2) segs.push_back({ n, w }); } else if (sscanf(l, "%d,%d,%d", &x, &y, &z) == 3) { xs.push_back(x); ys.push_back(y); zs.push_back(z); n++; } }
  for (uint32_t i = 0; i < n; i++) if (fd.push(xs[i] / 16.384f, ys[i] / 16.384f, zs[i] / 16.384f, b)) all.push_back(b);
  auto truth = [&](const Bump& q) { std::string s = where(q.at); return s == "knock1" || s == "knock3" ? 0 : s == "cup" ? 1 : s == "tap" ? 2 : s == "type" ? 3 : 4; };
  if (mode == "means") { for (int k = 0; k < 4; k++) { std::vector<std::vector<float>> q(F); for (auto& e : all) if (truth(e) == k) for (int i = 0; i < F; i++) q[i].push_back(e.f[i]); printf("  {"); for (int i = 0; i < F; i++) { std::sort(q[i].begin(), q[i].end()); printf("%s%.2ff", i ? ", " : " ", q[i][q[i].size() / 2]); } printf(" },\n"); } return 0; }
  int used[4] = { 0, 0, 0, 0 }; std::vector<bool> taught(all.size(), false);
  if (mode == "taught") { Teacher t; t.start(); for (int k = 0; k < 4; k++) for (size_t i = 0; i < all.size() && t.step == k; i++) if (truth(all[i]) == k) { taught[i] = true; t.add(all[i]); }
    if (!t.finished()) { puts("not enough examples"); return 1; } int tot, a, bb; int r = t.learn(m, tot, a, bb); printf("lesson: %d of %d right%s%s\n", r, tot, a < 0 ? "" : ", mixes ", a < 0 ? "" : NAMES[a]); }
  int tab[5][5] = {}; float far; double dmax[5] = {}; for (size_t i = 0; i < all.size(); i++) if (!taught[i]) { int t = truth(all[i]); tab[t][classify(m, all[i], &far)]++; dmax[t] = fmax(dmax[t], far); }
  printf("%-9s", "really"); for (int k = 0; k < 5; k++) printf("%8s", NAMES[k]); puts("   farthest"); for (int k = 0; k < 5; k++) { printf("%-9s", k < 4 ? NAMES[k] : "no cue"); for (int j = 0; j < 5; j++) printf("%8d", tab[k][j]); printf("   %.2f\n", dmax[k]); }
  Finder f2; f2.scale = scale; std::string cur; printf("noise %.1f mg, threshold %.0f mg\nheard:", fd.noise, fd.threshold());
  for (uint32_t i = 0; i < n; i++) { Heard h = { NONE, 0 }; if (f2.push(xs[i] / 16.384f, ys[i] / 16.384f, zs[i] / 16.384f, b)) h = ls.hear(m, b); Heard g = i % 33 ? Heard{ NONE, 0 } : ls.tick(i);
    for (Heard q : { h, g }) if (q.kind != NONE) { std::string s = where(i > 300 ? i - 300 : 0); if (s != cur) { printf("\n  %-7s", s.c_str()); cur = s; } printf(" %s%s", NAMES[q.kind], q.kind == KNOCK ? (" x" + std::to_string(q.count)).c_str() : ""); } }
  puts("");
}
