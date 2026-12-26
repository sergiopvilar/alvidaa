/* MIT. Quatro theme: a four-app Home in pt-BR (Plex, YouTube, Globoplay, Navegador).
 *
 * Layout borrows the greeting/clock header, top-right pills and brand-coloured backdrop glow
 * of "clean" Android TV launchers, and the translucent dock of wide brand tiles from tvOS.
 * Inputs are the pills (Dock band); pinned favorites come first in the dock, then Apps and the
 * two settings doors (ThemeSpec::appsAfterFavorites). Tile art ships in themes/quatro/ and is
 * keyed quatro_<name>; nothing here depends on icons reported by the TV for the four apps.
 */
#ifndef ALVIDAA_THEMES_QUATRO_HPP
#define ALVIDAA_THEMES_QUATRO_HPP
#include "theme.hpp"

namespace alvidaa {
namespace themes {
namespace quatro {

enum Brand { BrandNone, BrandPlex, BrandYoutube, BrandGloboplay, BrandBrowser };

inline Brand brandOf(const std::string& label) {
  std::string low = label;
  for (char& ch : low)
    if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
  auto has = [&low](const char* word) { return low.find(word) != std::string::npos; };
  if (has("plex")) return BrandPlex;
  if (has("youtube")) return BrandYoutube;
  if (has("globoplay")) return BrandGloboplay;
  if (has("browser") || has("navegador") || has("internet")) return BrandBrowser;
  return BrandNone;
}

inline uint32_t glowOf(Brand b, uint32_t fallback) {
  return b == BrandPlex        ? 0xffe5a00d
         : b == BrandYoutube   ? 0xffe01414
         : b == BrandGloboplay ? 0xfff0412a
         : b == BrandBrowser   ? 0xff0b5fd0
                               : fallback;
}

/* The Canvas cannot measure text; this is a deliberate over-estimate used only for spacing. */
inline int clockWidth(const std::string& s, int size) {
  double em = 0;
  for (char ch : s) em += ch == ':' ? 0.30 : ch == ' ' ? 0.28 : (ch >= '0' && ch <= '9') ? 0.58 : 0.74;
  return static_cast<int>(em * size) + 4;
}

inline size_t utf8Chars(const std::string& s) {
  size_t n = 0;
  for (char ch : s)
    if ((static_cast<unsigned char>(ch) & 0xc0u) != 0x80u) ++n;
  return n;
}

inline std::string dateText(const View& v) {
  static const char* const days[] = {"DOMINGO", "SEGUNDA-FEIRA", "TERÇA-FEIRA", "QUARTA-FEIRA",
                                     "QUINTA-FEIRA", "SEXTA-FEIRA", "SÁBADO"};
  static const char* const months[] = {"JANEIRO", "FEVEREIRO", "MARÇO", "ABRIL", "MAIO", "JUNHO",
                                       "JULHO", "AGOSTO", "SETEMBRO", "OUTUBRO", "NOVEMBRO", "DEZEMBRO"};
  return std::string(days[((v.weekday % 7) + 7) % 7]) + ", " + std::to_string(v.day) + " DE " +
         months[((v.month % 12) + 12) % 12];
}

inline const char* greeting(const View& v) {
  return v.hour < 5 ? "BOA NOITE" : v.hour < 12 ? "BOM DIA" : v.hour < 18 ? "BOA TARDE" : "BOA NOITE";
}

struct Hero {
  std::string title, sub;
  uint32_t dot = 0xff94a3b8, glow = 0xff3b5b8a;
};

inline Hero heroFor(const View& v) {
  Hero h;
  const auto& inputs = *v.inputs;
  const auto& shortcuts = *v.shortcuts;
  if (v.onShortcuts && v.shortcut >= 0 && static_cast<size_t>(v.shortcut) < shortcuts.size()) {
    const ShortcutView& sc = shortcuts[static_cast<size_t>(v.shortcut)];
    if (sc.isApps) {
      h.title = "Todos os apps";
      h.sub = (v.appsCount > 0 ? std::to_string(v.appsCount) + " apps instalados" : std::string("Gaveta de apps")) +
              "  ·  OK para abrir";
      h.dot = 0xfff8fafc;
    } else if (sc.isTvSettings) {
      h.title = "Ajustes da TV";
      h.sub = v.nativeSettings ? "Imagem, áudio e sistema  ·  OK para abrir"
                               : "Ajustes originais da TV  ·  OK para abrir";
    } else if (sc.isHomeSettings) {
      h.title = "Ajustes do launcher";
      h.sub = "Tema, entradas, apps, relógio e descanso  ·  OK para abrir";
      h.dot = 0xff38bdf8;
    } else if (sc.isPlaceholder) {
      h.title = "Favorito";
      h.sub = "Carregando favoritos…";
    } else {
      const Brand b = brandOf(sc.label);
      h.title = b == BrandBrowser ? "Navegador" : clipUtf8(sc.label, 26);
      h.sub = "Favorito fixado  ·  OK para abrir";
      h.glow = glowOf(b, sc.brandColor | 0xff000000u);
      h.dot = b == BrandYoutube ? 0xffff3b3b : b == BrandGloboplay ? 0xffff7a1a : b == BrandBrowser ? 0xff4da3ff : h.glow;
    }
  } else if (!inputs.empty() && v.dock >= 0 && static_cast<size_t>(v.dock) < inputs.size()) {
    const InputView& in = inputs[static_cast<size_t>(v.dock)];
    const bool live = in.connected && !v.snapshot;
    h.title = clipUtf8(in.label, 26);
    h.sub = v.snapshot ? "Status salvo" : in.connected ? "Sinal ao vivo" : in.signalKnown ? "Em espera" : "Sinal desconhecido";
    if (!in.portTag.empty()) h.sub += "  ·  " + in.portTag;
    h.sub += v.heroVerb == "OK to watch" ? "  ·  OK para assistir" : "  ·  OK para trocar";
    if (live) {
      h.dot = 0xff10b981;
      h.glow = 0xff0f9f72;
    }
  } else {
    h.title = "Início";
    h.sub = "Nenhuma entrada informada";
  }
  return h;
}

inline void drawBackground(Canvas& c, const View& v) {
  c.rect(0, 0, 1920, 1080, 0xff07080c);
  c.image("quatro_glow", 0, 0, 1620, 1080, withAlpha(heroFor(v).glow, 0.78));
  c.gradient(0, 594, 1920, 486, 0x0007080c, 0xb807080c);
}

/* Focused tiles grow 8% around their centre and gain a white ring. */
inline void tileBox(Canvas& c, bool focused, int& x, int& y, int& w, int& h, int& r) {
  if (!focused) return;
  const int gw = w * 8 / 100, gh = h * 8 / 100;
  x -= gw / 2;
  y -= gh / 2;
  w += gw;
  h += gh;
  r += 2;
  c.rect(x - 5, y - 5, w + 10, h + 10, 0xffffffff, r + 5);
}

inline void brandTile(Canvas& c, Brand b, int x, int y, int w, int h, int r) {
  const char* logo = "quatro_plex";
  if (b == BrandPlex) {
    c.gradient(x, y, w, h, 0xff0a0a0a, 0xff202020, r);
  } else if (b == BrandYoutube) {
    c.rect(x, y, w, h, 0xffffffff, r);
    logo = "quatro_youtube";
  } else if (b == BrandGloboplay) {
    c.rect(x, y, w, h, 0xfffb1f2e, r);
    /* op 3 style: low byte = corner radius, bit 8 = cover-crop (diagonal gradient, rounded). */
    c.add(3, x, y, w, h, 0, static_cast<unsigned>(r) | 256u, "quatro_globoplay_bg");
    logo = "quatro_globoplay";
  } else {
    c.rect(x, y, w, h, 0xff0b5fd0, r);
    logo = "quatro_navegador";
  }
  const int lw = w * 84 / 100, lh = h * 60 / 100;
  c.image(logo, x + (w - lw) / 2, y + (h - lh) / 2, lw, lh, 0);
}

inline void drawHome(Canvas& c, const View& v) {
  const auto& inputs = *v.inputs;
  const auto& shortcuts = *v.shortcuts;
  const Hero hero = heroFor(v);

  // Header: greeting, clock, divider and date.
  c.text(greeting(v), 96, 68, 600, 20, 0xffe2e8f0, 600);
  c.text(v.timeText, 96, 100, 760, 88, 0xfff8fafc, 300);
  const int afterClock = 96 + clockWidth(v.timeText, 88) + 26;
  c.rect(afterClock, 132, 2, 56, 0x59ffffff);
  c.text(dateText(v), afterClock + 28, 146, 720, 22, 0xffe2e8f0, 500);

  // Inputs as right-aligned pills (Dock band).
  const int start = (v.dock / 6) * 6;
  const int end = std::min(static_cast<int>(inputs.size()), start + 6);
  std::vector<std::string> labels;
  std::vector<int> widths;
  int total = 0;
  for (int i = start; i < end; i++) {
    labels.push_back(clipUtf8(inputs[static_cast<size_t>(i)].label, 16));
    widths.push_back(78 + static_cast<int>(utf8Chars(labels.back())) * 14);
    total += widths.back() + (i > start ? 16 : 0);
  }
  int px = 1824 - total;
  if (start) c.text("‹", px - 40, 118, 24, 28, 0xffa3aec2, 500, 1);
  for (int i = start; i < end; i++) {
    const InputView& in = inputs[static_cast<size_t>(i)];
    const int w = widths[static_cast<size_t>(i - start)];
    const bool focused = v.onDock && i == v.dock;
    if (focused) c.rect(px - 4, 102, w + 8, 68, 0x59ffffff, 34);
    c.rect(px, 106, w, 60, focused ? 0xfff8fafc : 0x1fffffff, 30);
    c.rect(px + 28, 131, 10, 10, in.connected && !v.snapshot ? 0xff10b981 : 0xff64748b, 5);
    c.text(labels[static_cast<size_t>(i - start)], px + 46, 121, w - 66, 22,
           focused ? 0xff0b0f17 : 0xfff1f5f9, 600, 1);
    if (v.onDock) v.hit(px, 106, w, 60, i);
    px += w + 16;
  }
  if (end < static_cast<int>(inputs.size())) c.text("›", 1832, 118, 24, 28, 0xffa3aec2, 500, 1);

  // Hero for whichever band has focus.
  c.text(hero.title, 112, 532, 1600, 104, 0xfff8fafc, 600);
  c.rect(112, 684, 12, 12, hero.dot, 6);
  c.text(hero.sub, 138, 671, 1600, 26, 0xffe2e8f0, 500);

  // Dock: favorites first, then Apps, TV settings and launcher settings.
  c.rect(96, 742, 1728, 236, 0x14ffffff, 48);
  const int count = static_cast<int>(shortcuts.size());
  int doors = 0;
  for (const ShortcutView& sc : shortcuts)
    if (sc.isDoor) ++doors;
  const int favs = count - doors;
  int favW = 0;
  if (favs > 0) favW = std::min(420, (1680 - 20 * (count - 1) - 132 * doors) / favs);
  int x = 120;
  for (int pass = 0; pass < 2; pass++) {  // focused tile last, so its ring overlaps its neighbours
    x = 120;
    for (int i = 0; i < count; i++) {
      const ShortcutView& sc = shortcuts[static_cast<size_t>(i)];
      const int slotW = sc.isDoor ? 132 : favW;
      const bool focused = v.onShortcuts && i == v.shortcut;
      if ((pass == 1) == focused) {
        int tx = x, ty = 766, tw = slotW, th = 188, r = 28;
        if (v.onShortcuts) v.hit(tx, ty, tw, th, i);
        tileBox(c, focused, tx, ty, tw, th, r);
        if (sc.isDoor) {
          c.rect(tx, ty, tw, th, 0xff1a2030, r);
          c.image(sc.isApps ? "quatro_apps" : sc.isTvSettings ? "quatro_ajustes_tv" : "quatro_launcher",
                  tx + (tw - 48) / 2, ty + th * 26 / 100, 48, 48, 0);
          c.text(sc.isApps ? "Apps" : sc.isTvSettings ? "TV" : "Launcher", tx, ty + th * 63 / 100, tw, 18,
                 0xffe2e8f0, 600, 1);
        } else if (sc.isPlaceholder) {
          c.rect(tx, ty, tw, th, 0xff1a2030, r);
          c.rect(tx + (tw - 64) / 2, ty + (th - 64) / 2, 64, 64, 0x18ffffff, 16);
        } else if (brandOf(sc.label) != BrandNone) {
          brandTile(c, brandOf(sc.label), tx, ty, tw, th, r);
        } else {
          c.gradient(tx, ty, tw, th, 0xff232a36, 0xff141822, r);
          if (!sc.iconKey.empty())
            c.image(sc.iconKey, tx + (tw - 64) / 2, ty + th * 20 / 100, 64, 64, 0);
          else {
            c.rect(tx + (tw - 64) / 2, ty + th * 20 / 100, 64, 64, sc.brandColor, 16);
            c.text(sc.initial, tx + (tw - 64) / 2, ty + th * 20 / 100 + 11, 64, 38, 0xffffffff, 600, 1);
          }
          c.text(clipUtf8(sc.label, 16), tx + 8, ty + th * 66 / 100, tw - 16, 22, 0xfff8fafc, 600, 1);
        }
      }
      x += slotW + 20;
    }
  }

  c.text(v.onShortcuts ? "↑ Entradas   ·   ← → Navegar   ·   OK para abrir"
                       : "↓ Apps   ·   ← → Navegar   ·   OK para trocar",
         112, 1004, 1200, 18, 0xffa3aec2, 500);
}

inline ThemeSpec spec() {
  return {"quatro", "Quatro", 0xfff8fafc, drawBackground, drawHome, true};
}

}  // namespace quatro
}  // namespace themes
}  // namespace alvidaa
#endif
