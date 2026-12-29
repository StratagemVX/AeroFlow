#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
enum { W = 1320, H = 850 };
#define BLUE 0x1461ea
#define INK 0x14233c
#define GRAY 0x475f7a
#define WHITE 0xffffff
#define BG 0xf4f7fb
#define PALE 0xeaf2ff
#define EDGE 0xdce5f0
#define RED 0xd82f45
#define GREEN 0x008969
#define ORANGE 0xcd6400
typedef unsigned Color;
static Color px[H][W];
static int top, bottom = H, offset, mx, my, pressed, wheel, scroll;
static int min2(int a, int b) { return a < b ? a : b; }
static int max2(int a, int b) { return a > b ? a : b; }
static double clamp(double a, double b, double d) {
  return a < b ? b : a > d ? d : a;
}
static Color blend(Color a, Color b, int t) {
  return (
      ((((a & 0xff00ff) * (256 - t) + (b & 0xff00ff) * t) >> 8) & 0xff00ff) |
      ((((a & 0xff00) * (256 - t) + (b & 0xff00) * t) >> 8) & 0xff00));
}
static void rect(int x, int y, int w, int h, Color k) {
  y -= offset;
  int l = max2(x, 0), r = min2(x + w, W);
  for (int j = max2(top, y); j < min2(y + h, bottom); j++)
    for (int i = l; i < r; i++)
      px[j][i] = k;
}
static void roundbox(int x, int y, int w, int h, int r, Color k) {
  r = min2(r, min2(w, h) / 2);
  rect(x, y + r, w, h - 2 * r, k);
  for (int i = 0; i < r; i++) {
    int a = r - (int)(sqrt(r * r - (r - i - .5) * (r - i - .5)) + .5);
    rect(x + a, y + i, w - 2 * a, 1, k);
    rect(x + a, y + h - 1 - i, w - 2 * a, 1, k);
  }
}
static void card(int x, int y, int w, int h) {
  roundbox(x, y + 2, w, h, 14, 0xe7edf5);
  roundbox(x, y, w, h, 14, EDGE);
  roundbox(x + 1, y + 1, w - 2, h - 2, 13, WHITE);
}
static stbtt_fontinfo fonts[2];
static void initfonts(void) {
  for (int i = 0; i < 2; i++) {
    FILE *f = fopen(i ? "public/Bold.ttf"
                      : "public/Regular.ttf",
                    "rb");
    if (!f) {
      fprintf(stderr,
              "Run from AeroFlow and keep public beside the program.\n");
      exit(1);
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    unsigned char *p = malloc(n);
    if (!p || fread(p, 1, n, f) != (size_t)n ||
        !stbtt_InitFont(&fonts[i], p, 0))
      exit(2);
    fclose(f);
  }
}
typedef struct {
  int w, h, x, y;
  float adv;
  unsigned char *a;
} Glyph;
static Glyph glyph[2][64][128];
static Glyph *getglyph(int size, int ch) {
  if (ch < 32 || ch > 126)
    ch = 63;
  int b = size < 0;
  size = abs(size);
  Glyph *g = &glyph[b][size][ch];
  if (!g->adv) {
    int a;
    float z = stbtt_ScaleForMappingEmToPixels(&fonts[b], size);
    stbtt_GetCodepointHMetrics(&fonts[b], ch, &a, NULL);
    g->adv = z * a;
    g->a = stbtt_GetCodepointBitmap(&fonts[b], z, z, ch, &g->w, &g->h, &g->x,
                                    &g->y);
  }
  return g;
}
static int tw(int n, const char *s) {
  double w = 0;
  while (*s)
    w += getglyph(n, *s++)->adv;
  return (int)ceil(w);
}
static void text(int x, int y, int n, Color k, const char *s) {
  double left = x;
  y += abs(n) * .82 - offset;
  if (y < top - 24 || y > bottom + 48)
    return;
  for (; *s; s++) {
    Glyph *g = getglyph(n, *s);
    int x0 = (int)(left + .5) + g->x;
    left += g->adv;
    for (int j = 0; j < g->h; j++) {
      int v = y + j + g->y;
      if (v < top || v >= bottom)
        continue;
      for (int i = 0; i < g->w; i++) {
        int u = x0 + i;
        if (u >= 0 && u < W)
          px[v][u] = blend(px[v][u], k, g->a[j * g->w + i]);
      }
    }
  }
}
static void center(int x, int y, int n, Color k, const char *s) {
  text(x - tw(n, s) / 2, y - abs(n) / 2, n, k, s);
}
static int para(int x, int y, int w, int size, Color k, const char *s) {
  while (*s) {
    int i = 0, a = 0;
    float len = 0;
    while (s[i] && s[i] != '\n' && i < 200) {
      len += getglyph(size, s[i])->adv;
      if (len > w)
        break;
      if (s[i] == ' ')
        a = i;
      i++;
    }
    if (s[i] && s[i] != '\n' && a)
      i = a;
    if (!i && *s != '\n')
      i++;
    text(x, y, size, k, fmt("%.*s", i, s));
    y += abs(size) + 6;
    s += i;
    if (*s)
      s++;
  }
  return y;
}
static int inside(int x, int y, int w, int h) {
  return mx >= x && mx < x + w && my + offset >= y && my + offset < y + h;
}
static int button(int x, int y, int w, const char *label, Color k) {
  int over = inside(x, y, w, 36);
  roundbox(x, y, w, 36, 8, k == WHITE ? EDGE : k);
  roundbox(x + 1, y + 1, w - 2, 34, 7,
           over ? blend(k, k == BLUE ? INK : BLUE, 34) : k);
  int n = -14;
  while (tw(n, label) > w - 8 && n < -10)
    n++;
  center(x + w / 2, y + 18, n,
         k == BLUE || k == INK ? WHITE
         : k == PALE           ? BLUE
         : k == 0xffeff1       ? RED
                               : INK,
         label);
  if (pressed && over) {
    pressed = 0;
    return 1;
  }
  return 0;
}
static int btn(int x, int y, int w, const char *s) {
  return button(x, y, w, s, WHITE);
}
