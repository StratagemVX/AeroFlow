// AeroFlow desktop. All state, animation, input and rendering run in C11.
#include "airport.h"
#include "raylib.h"
#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) (Color){(0x##x >> 16) & 255, (0x##x >> 8) & 255, 0x##x & 255, 255}
#define BG C(09131F)
#define PANEL C(101F30)
#define LIFT C(192E43)
#define EDGE C(284057)
#define INK C(F0F6FF)
#define DIM C(ABC0D4)
#define MINT C(6CF1CE)
#define SKY C(82BCFF)
#define AMBER C(FFC276)
#define CORAL C(FF888A)
#define DARK C(072329)
#define V(x, y)                                                                \
  (Vector2) { (float)(x), (float)(y) }
enum { W = 1440, H = 900 };
enum { SIM, VIS, STUDY };
static Engine world, lab;
static Font regular, bold;
static Vector2 mouse;
static bool tap, hot, paused, running, depart, modal, night, blocked;
static int offsetPage;
static int mode = SIM, speed = 1, step, level, first;
static Topic topic = LIST;
static float timer, anim = 1, elapsed, toastTime;
static char entry[9], notice[128];
static const char *fmt(const char *format, ...) {
  static char b[128][256];
  static unsigned n;
  char *p = b[n++ % 128];
  va_list args;
  va_start(args, format);
  vsnprintf(p, 256, format, args);
  va_end(args);
  return p;
}
static void toast(const char *s) {
  snprintf(notice, sizeof notice, "%s", s);
  toastTime = 2.8f;
}
static float width(const char *s, int size, bool heavy) {
  return MeasureTextEx(heavy ? bold : regular, s, size, .35f).x;
}
static void text(int x, int y, int size, Color color, const char *s) {
  Font f = size < 0 ? bold : regular;
  DrawTextEx(f, s, V(x, y), abs(size), .35f, color);
}
static void middle(int x, int y, int z, Color c, const char *s) {
  text(x - (int)width(s, abs(z), z < 0) / 2, y - abs(z) / 2, z, c, s);
}
static void right(int x, int y, int z, Color c, const char *s) {
  text(x - (int)width(s, abs(z), z < 0), y, z, c, s);
}
static void paragraph(int x, int y, int w, int size, Color col, const char *s) {
  char line[320] = {0};
  int n = 0;
  while (*s) {
    int len = (int)strcspn(s, " ");
    if (n &&
        width(line, size, false) + width(fmt(" %.*s", len, s), size, false) >
            w) {
      text(x, y, size, col, line);
      y += size + 7;
      n = 0;
    }
    if (n)
      line[n++] = ' ';
    memcpy(line + n, s, len);
    n += len;
    line[n] = 0;
    s += len;
    if (*s)
      s++;
  }
  text(x, y, size, col, line);
}
static void box(int x, int y, int w, int h, int r, Color c) {
  if (w <= 0 || h <= 0)
    return;
  if (r <= 0)
    DrawRectangle(x, y, w, h, c);
  else
    DrawRectangleRounded((Rectangle){x, y, w, h},
                         fminf(1, 2.f * r / fminf(w, h)), 10, c);
}
static void stroke(int x, int y, int w, int h, int r, Color c, Color fill) {
  box(x, y, w, h, r, c);
  box(x + 1, y + 1, w - 2, h - 2, r - 1, fill);
}
static void panel(int x, int y, int w, int h) {
  stroke(x, y, w, h, 16, EDGE, PANEL);
}
static void line(int x, int y, int xx, int yy, int t, Color c) {
  DrawLineEx(V(x, y), V(xx, yy), t, c);
}
static void arrow(int x, int y, int xx, int yy, Color col) {
  float a = atan2f(yy - y, xx - x);
  line(x, y, xx, yy, 2, col);
  for (int p = -1; p <= 1; p += 2)
    line(xx, yy, xx - 9 * cosf(a + p * .5f), yy - 9 * sinf(a + p * .5f), 2,
         col);
}
static bool hit(int x, int y, int w, int h) {
  return !blocked && CheckCollisionPointRec(mouse, (Rectangle){x, y, w, h});
}
// 0 normal, 1 primary, 2 selected, 3 alert, -1 unavailable.
static bool button(int x, int y, int w, int h, const char *s, int type) {
  bool hover = type >= 0 && hit(x, y, w, h);
  if (hover)
    hot = true;
  Color bg = type == 1   ? MINT
             : type == 2 ? C(17403F)
             : type == 3 ? C(432937)
             : type < 0  ? PANEL
                         : LIFT;
  if (hover)
    bg = ColorBrightness(bg, .12f);
  stroke(x, y, w, h, 9,
         hover || type == 1 ? MINT
         : type == 2        ? C(28625F)
         : type == 3        ? C(764253)
                            : EDGE,
         bg);
  middle(x + w / 2, y + h / 2, -17,
         type == 1   ? DARK
         : type == 2 ? MINT
         : type == 3 ? CORAL
         : type < 0  ? C(6B8197)
                     : INK,
         s);
  if (hover && tap) {
    tap = false;
    return true;
  }
  return false;
}
static void pill(int x, int y, int w, const char *s, Color c) {
  box(x, y, w, 28, 7, Fade(c, .12f));
  middle(x + w / 2, y + 14, -15, c, s);
}
static float smooth(float t) { return t * t * (3 - 2 * t); }
static void plane(float x, float y, float angle, float z, Color c) {
  // A swept wing, tapered tail and separate engines, in aircraft coordinates.
  static const int hull[][2] = {
      {25, 0},   {21, 3},  {6, 4},     {-6, 23},  {-10, 23}, {-5, 4},
      {-16, 3},  {-21, 9}, {-24, 9},   {-21, 0},  {-24, -9}, {-21, -9},
      {-16, -3}, {-5, -4}, {-10, -23}, {-6, -23}, {6, -4},   {21, -3}};
  float co = cosf(angle) * z, si = sinf(angle) * z;
  for (int layer = 0; layer < 2; layer++) {
    Vector2 p[18];
    float dx = x + (layer ? 0 : 4), dy = y + (layer ? 0 : 6);
    for (int i = 0; i < 18; i++)
      p[i] = V(dx + co * hull[i][0] - si * hull[i][1],
               dy + si * hull[i][0] + co * hull[i][1]);
    for (int i = 0; i < 18; i++) {
      Vector2 a = p[i], b = p[(i + 1) % 18];
      Color shade =
          layer ? (i < 9 ? c : ColorBrightness(c, -.11f)) : Fade(BLACK, .23f);
      if ((a.x - dx) * (b.y - dy) > (b.x - dx) * (a.y - dy))
        DrawTriangle(V(dx, dy), b, a, shade);
      else
        DrawTriangle(V(dx, dy), a, b, shade);
    }
  }
  for (int i = -1; i <= 1; i += 2) {
    DrawLineEx(V(x + co * 5 - si * i * 9, y + si * 5 + co * i * 9),
               V(x - co - si * i * 9, y - si + co * i * 9), 3 * z, c);
    DrawCircle(x - co * 7 - si * i * 22, y - si * 7 + co * i * 22, 1.7f,
               i > 0 ? CORAL : MINT);
  }
  DrawCircle(x + co * 17, y + si * 17, 2 * z, DARK);
}
static void runway(int y, int lane) {
  box(95, y - 42, 792, 84, 12, C(425A60));
  box(99, y - 36, 784, 72, 8, C(15232F));
  for (int i = -1; i <= 1; i += 2) {
    line(111, y + i * 28, 871, y + i * 28, 2, C(81959C));
    for (int k = 112; k < 880; k += 28)
      DrawCircle(k, y + i * 33, night ? 2.4f : 1.5f, AMBER);
    for (int k = 0; k < 7; k++)
      box(i < 0 ? 119 : 838, y - 21 + 6 * k, 25, 3, 0, DIM);
  }
  for (int i = 207; i < 787; i += 34)
    box(i, y - 1, 18, 2, 0, DIM);
  middle(175, y, -20, INK, lanes[lane]);
  middle(807, y, -20, INK, lane ? "09R" : "27R");
}
static void map(const Airport *a) {
  // All airport coordinates are local to the 982 x 500 field.
  Color grass = night ? C(112A33) : C(204642),
        tarmac = night ? C(203547) : C(3A535C);
  box(0, 0, 982, 500, 12, grass);
  for (int i = 1; i < 98; i += 4)
    line(i * 10, 0, i * 10, 500, 1, Fade(MINT, .043f));
  for (int i = 1; i < 50; i += 4)
    line(0, i * 10, 982, i * 10, 1, Fade(MINT, .043f));
  for (int k = 0; k < 160; k++) {
    int x = 9 + (k * 359) % 961, y = 10 + (k * 77 + k * k * 23) % 478;
    if (x > 74 && x < 907 && y > 37 && y < 460)
      continue;
    DrawCircle(x + 2, y + 3, 4 + k % 4, Fade(BLACK, .24f));
    DrawCircle(x, y, 4 + k % 4, k % 2 ? C(26574C) : C(2B6050));
  }
  box(214, 143, 554, 214, 15, tarmac);
  for (int i = 0; i < 2; i++) {
    int y = i ? 348 : 152;
    for (int j = 0; j < 2; j++) {
      int x = j ? 838 : 144;
      line(x, 80, x, 420, 25, tarmac);
      line(x, 80, x, 420, 2, AMBER);
    }
    line(144, y, 838, y, 25, tarmac);
    line(144, y, 838, y, 2, AMBER);
    runway(i ? 420 : 80, i);
    for (int j = 0; j < 3; j++) {
      int x = 319 + 172 * j;
      line(x, y, x, i ? 290 : 210, 2, AMBER);
      int g = i * 3 + j + 1;
      int yy = i ? 310 : 190;
      stroke(x - 33, yy - 26, 66, 52, 4, C(84979A), tarmac);
      middle(x + 57, yy, -16, a->gate[g].occupant ? MINT : DIM, fmt("A%d", g));
      for (int p = -1; p <= 1; p += 2)
        DrawCircle(x + p * 32, y, 2, SKY);
      box(x - 9, i ? 270 : 207, 18, 23, 3, C(839BA8));
    }
  }
  box(248, 225, 498, 61, 6, Fade(BLACK, .32f));
  box(242, 219, 498, 61, 6, C(718B9C));
  box(242, 219, 498, 53, 6, C(BCD0D5));
  for (int j = 0; j < 18; j++) {
    box(252 + j * 27, 262, 18, 4, 1, night ? AMBER : C(547184));
    if (j < 5 || j > 12)
      box(254 + j * 27, 229, 14, 24, 2, C(91AAB7));
  }
  middle(491, 244, -19, DARK, "A E R O F L O W");
  for (int j = 0; j < 2; j++) {
    int x = j ? 800 : 182;
    DrawCircle(x + 5, 256, 19, Fade(BLACK, .25));
    DrawCircle(x, 250, 18, C(8298A1));
    DrawCircle(x, 250, 12, C(293F55));
    DrawCircle(x, 250, 5, AMBER);
  }
  for (int i = a->head; i; i = a->f[i].next) {
    const Flight *f = &a->f[i];
    if (f->phase == WAITING)
      continue;
    int g = f->gate - 1;
    float gx = 319 + 172 * (g % 3), gy = g < 3 ? 190 : 310;
    if (f->phase == PARKED || f->phase == READY) {
      plane(gx, gy, g < 3 ? PI / 2 : -PI / 2, .87f,
            f->phase == PARKED ? INK : AMBER);
      continue;
    }
    bool land = f->phase == LANDING, r = f->lane;
    float t = land ? f->progress : 1 - f->progress;
    float y = r ? 420 : 80, x = r ? 144 : 838, ty = g < 3 ? 152 : 348;
    Vector2 route[] = {V(r ? 950 : 32, y), V(x, y), V(x, ty), V(gx, ty),
                       V(gx, gy)};
    float times[] = {0, .47f, .64f, .9f, 1};
    int j = 0;
    while (j < 3 && t > times[j + 1])
      j++;
    Vector2 p = route[j], q = route[j + 1];
    float u = (t - times[j]) / (times[j + 1] - times[j]);
    float xx = p.x + (q.x - p.x) * u, yy = p.y + (q.y - p.y) * u;
    Color c = f->priority ? CORAL : land ? MINT : AMBER;
    for (int k = 0; k < 4; k++)
      DrawLineEx(route[k], route[k + 1], 3, Fade(c, .45));
    plane(xx, yy, atan2f(q.y - p.y, q.x - p.x) + (land ? 0 : PI),
          1.01f + fmaxf(0, .25f - t), c);
    int tagX = (int)fminf(920, fmaxf(62, xx)),
        tagY = yy + (yy < 250 ? -39 : 39);
    box(tagX - 51, tagY - 13, 102, 26, 6, BG);
    middle(tagX, tagY, -16, c, f->id);
  }
  if (a->weather == 1)
    for (int i = 0; i < 170; i++) {
      int x = 10 + (i * 641) % 970, y = 12 + (int)(i * 73 + a->now * 230) % 474;
      line(x, y, x - 4, y + 11, 1, Fade(SKY, .52));
    }
  if (a->weather == 2)
    for (int i = 0; i < 20; i++)
      DrawCircleGradient(90 + (int)(i * 273 + a->now * 12) % 800,
                         90 + i * 83 % 320, 168, Fade(WHITE, .15),
                         Fade(WHITE, 0));
}
static void changeMode(int m) {
  mode = m;
  offsetPage = 0;
  toastTime = 0;
  running = false;
  first = step = 0;
  timer = 0;
  anim = 0;
  if (m == STUDY)
    lesson(&lab, topic);
  if (m == VIS)
    step = world.count;
}
static void topbar(void) {
  box(0, 0, W, 84, 0, PANEL);
  line(0, 83, W, 83, 1, EDGE);
  plane(53, 41, -.53f, .93f, MINT);
  text(93, 22, -35, INK, "AeroFlow");
  const char *nav[] = {"Airport simulator", "DSA visualizer",
                       "Step-by-step learning"};
  for (int i = 0; i < 3; i++) {
    int x = 303 + i * 236;
    if (button(x, 19, 225, 46, nav[i], mode == SIM + i ? 2 : 0))
      changeMode(SIM + i);
  }
  int n = (int)world.a.now;
  DrawCircle(1130, 42, 5, mode == SIM && !paused && !modal ? MINT : AMBER);
  text(1144, 31, -18, mode == SIM && !paused && !modal ? MINT : AMBER,
       mode == SIM && !paused && !modal ? "Live" : "Paused");
  right(1406, 28, -24, INK,
        fmt("%02d:%02d:%02d", (10 + n / 3600) % 24, n / 60 % 60, n % 60));
}
static void form(void) {
  box(0, 0, W, H, 0, Fade(BLACK, .64f));
  panel(455, 243, 530, 414);
  text(490, 275, -29, INK, "Request landing");
  text(490, 328, 19, DIM, "Flight ID    /    1 to 8 letters or numbers");
  stroke(490, 360, 460, 58, 8, MINT, BG);
  text(507, 374, -26, INK,
       fmt("%s%s", entry, (int)(elapsed * 2) % 2 ? "|" : ""));
  for (int key = GetCharPressed(); key; key = GetCharPressed()) {
    size_t n = strlen(entry);
    if (n < 8 && key < 128 && isalnum(key)) {
      entry[n] = toupper(key);
      entry[n + 1] = 0;
    }
  }
  if (IsKeyPressed(KEY_BACKSPACE) && *entry)
    entry[strlen(entry) - 1] = 0;
  const char *type[] = {"Routine", "Urgent", "Critical"};
  for (int j = 0; j < 3; j++)
    if (button(490 + j * 156, 441, 148, 44, type[j], level == j ? 2 : 0))
      level = j;
  paragraph(490, 502, 450, 18, DIM,
            level ? "Emergencies get the next eligible landing. A flight "
                    "already on the runway finishes its route."
                  : "Join the rear of the arrival queue. Routine aircraft keep "
                    "their arrival order.");
  if (button(490, 582, 142, 46, "Cancel", 0) || IsKeyPressed(KEY_ESCAPE)) {
    modal = false;
    return;
  }
  if (button(648, 582, 302, 46, "Add aircraft", 1) || IsKeyPressed(KEY_ENTER)) {
    if (request(&world, entry, level)) {
      modal = false;
      toast(fmt("%s joined the %s", entry,
                level ? "priority queue" : "arrival queue"));
    } else
      toast("Use a unique ID. The airport holds 24 active aircraft.");
  }
}
static void airport(void) {
  Airport *a = &world.a;
  text(30, 111, -32, INK, "Airport operations");
  if (button(548, 104, 107, 43, paused ? "Resume" : "Pause", 1) ||
      (!blocked && IsKeyPressed(KEY_SPACE)))
    paused = !paused;
  if (button(665, 104, 75, 43, fmt("%dx", speed), 0))
    speed = speed == 4 ? 1 : speed * 2;
  if (button(750, 104, 96, 43, "+ 5 sec", 0)) {
    tick(&world, 5);
    paused = true;
  }
  if (button(856, 104, 99, 43, "Undo", world.undo.n ? 0 : -1)) {
    restore(&world, false);
    paused = true;
  }
  if (button(965, 104, 99, 43, "Redo", world.redo.n ? 0 : -1)) {
    restore(&world, true);
    paused = true;
  }
  if (button(1074, 104, 100, 43, "Reset", 0)) {
    demo(&world);
    paused = true;
    first = 0;
  }
  if (button(1184, 104, 226, 43, "+   Add aircraft", 1)) {
    entry[0] = 0;
    level = 0;
    modal = true;
  }
  panel(30, 169, 1010, 600);
  text(51, 198, -17, SKY, "AIRFIELD   /   02 RUNWAYS");
  for (int j = 0; j < 3; j++)
    if (button(555 + 112 * j, 185, 102, 39, skies[j], j == a->weather ? 2 : 0))
      weather(&world, j);
  if (button(904, 185, 114, 39, night ? "Day lights" : "Night lights", 0))
    night = !night;
  BeginMode2D((Camera2D){.offset = {44, 242}, .zoom = 1});
  map(a);
  EndMode2D();
  panel(1056, 169, 354, 600);
  text(1078, 192, -23, INK, "Control tower");
  for (int j = 0; j < LANES; j++) {
    int y = 240 + j * 65, i = a->busy[j];
    Flight *f = &a->f[i];
    Color c = !i                    ? DIM
              : f->priority         ? CORAL
              : f->phase == LANDING ? MINT
                                    : AMBER;
    text(1078, y, -19, INK, lanes[j]);
    text(1144, y, -19, c, i ? f->id : "Available");
    if (i)
      right(1386, y, 17, DIM,
            fmt("%s  A%d", f->phase == LANDING ? "Land" : "Depart", f->gate));
    box(1078, y + 33, 307, 5, 2, LIFT);
    if (i)
      box(1078, y + 33, 307 * f->progress, 5, 2, c);
  }
  for (int j = 0; j < 2; j++)
    if (button(1075 + 161 * j, 378, 155, 39,
               j ? fmt("Departures  %d", a->out.count)
                 : fmt("Arrivals  %d", a->in.count + a->emergency.count),
               j == depart ? 2 : 0)) {
      depart = j;
      first = 0;
    }
  const Queue *q = depart ? &a->out : &a->in;
  int n = q->count + (depart ? 0 : a->emergency.count), ids[CAP];
  int k = 0;
  if (!depart)
    for (; k < a->emergency.count; k++) {
      int i = a->emergency.slot[k], j = k;
      while (j > 0 && (a->f[ids[j - 1]].priority < a->f[i].priority ||
                       (a->f[ids[j - 1]].priority == a->f[i].priority &&
                        a->f[ids[j - 1]].ticket > a->f[i].ticket))) {
        ids[j] = ids[j - 1];
        j--;
      }
      ids[j] = i;
    }
  for (int j = 0; j < q->count; j++)
    ids[k++] = q->slot[(q->front + j) % CAP];
  if (first >= n)
    first = n ? ((n - 1) / 5) * 5 : 0;
  for (int j = first; j < n && j < first + 5; j++) {
    Flight *f = &a->f[ids[j]];
    int y = 441 + (j - first) * 43;
    text(1078, y, -18, INK, f->id);
    text(1195, y, 17, f->priority ? CORAL : DIM,
         f->priority == 2 ? "Critical"
         : f->priority    ? "Urgent"
         : depart         ? fmt("Gate A%d", f->gate)
                          : "Routine");
    right(1385, y, 17, DIM, fmt("%ds", (int)(a->now - f->since)));
    line(1079, y + 32, 1385, y + 32, 1, EDGE);
  }
  if (!n)
    middle(1233, 514, 18, DIM, "No waiting aircraft");
  if (n > 5) {
    if (button(1076, 657, 89, 35, "Back", first ? 0 : -1))
      first -= 5;
    middle(1235, 675, 17, DIM, fmt("%d / %d", first / 5 + 1, (n + 4) / 5));
    if (button(1303, 657, 85, 35, "More", first + 5 < n ? 0 : -1))
      first += 5;
  }
  if (button(1075, 707, 316, 43, "Emergency landing", 3)) {
    entry[0] = 0;
    level = 2;
    modal = true;
  }
  float wait = 0;
  int queued = 0, occupied = 0;
  for (int i = a->head; i; i = a->f[i].next) {
    Flight *f = &a->f[i];
    if (f->gate)
      occupied++;
    if (f->phase == WAITING || f->phase == READY) {
      queued++;
      wait += a->now - f->since;
    }
  }
  const char *keys[] = {"Active flights", "Gates reserved", "Average wait",
                        "Departed"};
  const char *vals[] = {fmt("%02d", a->active), fmt("%d / 6", occupied),
                        fmt("%.1f s", queued ? wait / queued : 0),
                        fmt("%02d", a->completed)};
  for (int j = 0; j < 4; j++) {
    int x = 30 + 255 * j;
    panel(x, 786, 244, 92);
    text(x + 19, 799, 17, DIM, keys[j]);
    text(x + 19, 826, -31, j == 2 ? AMBER : INK, vals[j]);
  }
  if (button(1056, 786, 354, 92, "Inspect live structures   >", 2))
    changeMode(VIS);
}

#include "diagrams.h"
#include "practice.h"

static void selectTopic(Topic t) {
  topic = t;
  offsetPage = 0;
  running = false;
  step = 0;
  timer = anim = 0;
  if (mode == STUDY)
    lesson(&lab, t);
  else
    step = world.count;
}
static void seek(int next) {
  step = next;
  anim = timer = 0;
  offsetPage = 0;
}
static void detail(const View *b, const View *v, const Event *ev, bool out) {
  const char *title = ev ? ev->title : names[topic];
  const char *explain = ev ? ev->why : intro[topic];
  const char *code = ev ? ev->code : expr[topic];
  const char *cost = ev ? ev->cost : costText[topic];
  panel(917, 247, 493, 506);
  text(943, 270, -16, MINT, ev ? "OPERATION" : "HOW IT WORKS");
  text(943, 303, -24, INK, title);
  paragraph(943, 347, 442, 19, DIM, explain);
  box(939, 476, 450, 114, 9, BG);
  text(956, 489, -15, SKY, "C   /   OPERATION");
  int y = 515;
  while (*code) {
    int n = strcspn(code, "\n");
    text(956, y, 18, INK, fmt("%.*s", n, code));
    code += n;
    if (*code)
      code++;
    y += 23;
  }
  text(944, 610, -17, AMBER, cost);
  line(942, 646, 1383, 646, 1, EDGE);
  if (!ev) {
    text(944, 662, -15, MINT, "CURRENT STATE");
    text(944, 700, 19, INK, summary(v, topic, out));
    return;
  }
  text(944, 662, -15, DIM, "BEFORE");
  text(1035, 660, 17, DIM, summary(b, topic, out));
  text(944, 706, -15, MINT, "AFTER");
  text(1035, 704, 17, INK, summary(v, topic, out));
}
static void learn(float dt) {
  bool guided = mode == STUDY;
  const Engine *e = guided ? &lab : &world;
  text(30, 103, -30, INK, guided ? "Step-by-step learning" : "DSA visualizer");
  if (guided && button(1202, 99, 208, 44, "Test yourself", 1)) {
    quiz = true;
    choice = -1;
    running = false;
  }
  right(guided ? 1178 : 1404, 113, 18, DIM,
        guided ? "Practice airport   /   Your live flights are preserved"
               : "Live airport   /   Simulation paused for inspection");
  for (int i = 0; i < TOPICS; i++) {
    if (button(30 + i * 278, 168, 268, 51, fmt("0%d     %s", i + 1, names[i]),
               topic == (Topic)i ? 2 : 0) ||
        (!blocked && IsKeyPressed(KEY_ONE + i)))
      selectTopic((Topic)i);
  }
  int ids[HISTORY + 1], n = 0;
  for (int j = 0; j < e->count; j++)
    if (eventAt(e, j)->topic == topic)
      ids[n++] = j;
  if (!guided)
    ids[n++] = e->count;
  int at = 0;
  while (at < n - 1 && ids[at] < step)
    at++;
  if (running) {
    timer += dt;
    if (timer >= 4.5f) {
      if (at < n - 1) {
        seek(ids[++at]);
      } else
        running = false;
    }
  }
  step = ids[at];
  const Event *ev = eventAt(e, step);
  View current = snapshot(e);
  const View *v = ev ? &ev->after : &current, *b = ev ? &ev->before : v;
  bool out = ev ? ev->departures : depart;
  panel(30, 247, 868, 506);
  text(60, 269, -23, INK,
       topic == FIFO ? (out ? "Departure queue" : "Arrival queue")
                     : names[topic]);
  if (!ev && topic == FIFO &&
      button(493, 261, 200, 37, out ? "Show arrivals" : "Show departures", 0)) {
    depart = !depart;
    offsetPage = 0;
  }
  if (ev && ev->focus) {
    int i = ev->focus;
    const char *id = v->a.f[i].id[0] ? v->a.f[i].id : b->a.f[i].id;
    pill(430, 267, 144, id, MINT);
  }
  text(60, 309, 18, DIM, rule[topic]);
  anim = fminf(1, anim + dt / .88f);
  float t = smooth(anim);
  if (topic == RING)
    ring(b, v, t);
  else if (topic == STACK)
    stackView(b, v, t);
  else
    nodes(b, v, ev ? ev->focus : 0, out, t);
  detail(b, v, ev, out);
  panel(30, 773, 1380, 104);
  text(57, 793, -18, INK,
       ev ? fmt("%s %02d / %02d", guided ? "Step" : "Event", at + 1,
                guided ? n : n - 1)
          : "Current state");
  text(57, 833, 16, DIM,
       ev      ? fmt("Simulation time    %.1f s", v->a.now)
       : n > 1 ? "Previous shows past changes"
               : "No recorded operations yet");
  int bar = 366;
  box(315, 820, bar, 8, 4, LIFT);
  box(315, 820, (int)(bar * (at + 1.f) / n), 8, 4, MINT);
  if (hit(315, 795, bar, 61)) {
    hot = true;
    if (tap) {
      running = false;
      seek(ids[(int)fminf(n - 1, (mouse.x - 315) * n / bar)]);
      tap = false;
    }
  }
  if (button(716, 800, 100, 49, "Restart", n > 1 ? 0 : -1) ||
      (!blocked && IsKeyPressed(KEY_HOME))) {
    running = false;
    seek(ids[0]);
  }
  if (button(828, 800, 116, 49, "Previous", at ? 0 : -1) ||
      (at && !blocked && IsKeyPressed(KEY_LEFT))) {
    running = false;
    seek(ids[at - 1]);
  }
  if (button(956, 800, 114, 49, running ? "Pause" : "Play", n > 1 ? 1 : -1) ||
      (n > 1 && !blocked && IsKeyPressed(KEY_SPACE))) {
    running = !running;
    timer = 0;
    if (running && at == n - 1)
      seek(ids[0]);
  }
  if (button(1082, 800, 111, 49, "Next  >", at < n - 1 ? 0 : -1) ||
      (at < n - 1 && !blocked && IsKeyPressed(KEY_RIGHT))) {
    running = false;
    seek(ids[at + 1]);
  }
  if (button(1205, 800, 183, 49, guided ? "Next topic" : "Current state", 2)) {
    if (guided)
      selectTopic((topic + 1) % TOPICS);
    else {
      running = false;
      seek(e->count);
    }
  }
}
static void ui(float dt) {
  elapsed += dt;
  hot = false;
  blocked = modal || quiz;
  if (!blocked) {
    if (IsKeyPressed(KEY_F1))
      changeMode(SIM);
    if (IsKeyPressed(KEY_F2))
      changeMode(VIS);
    if (IsKeyPressed(KEY_F3))
      changeMode(STUDY);
    if (IsKeyPressed(KEY_ESCAPE) && mode != SIM)
      changeMode(SIM);
  }
  ClearBackground(BG);
  topbar();
  if (mode == SIM) {
    if (!paused && !modal)
      tick(&world, dt * speed);
    airport();
  } else
    learn(dt);
  if (quiz) {
    blocked = false;
    practice();
  }
  if (modal) {
    blocked = false;
    form();
  }
  if (toastTime > 0) {
    toastTime -= dt;
    box(404, 795, 636, 57, 11, MINT);
    middle(722, 824, -18, DARK, notice);
  }
}
static void setup(void) {
  const char *paths[] = {"public/Regular.ttf", "public/Bold.ttf"};
  Font *fonts[] = {&regular, &bold};
  for (int j = 0; j < 2; j++) {
    const char *path = TextFormat("%s%s", GetApplicationDirectory(), paths[j]);
    if (!FileExists(path))
      path = paths[j];
    *fonts[j] =
        FileExists(path) ? LoadFontEx(path, 48, NULL, 0) : GetFontDefault();
    if (!fonts[j]->texture.id)
      *fonts[j] = GetFontDefault();
    SetTextureFilter(fonts[j]->texture, TEXTURE_FILTER_BILINEAR);
  }
  demo(&world);
}
static void shutdownApp(void) {
  if (regular.texture.id != GetFontDefault().texture.id)
    UnloadFont(regular);
  if (bold.texture.id != GetFontDefault().texture.id)
    UnloadFont(bold);
  CloseWindow();
}
#ifndef AEROFLOW_RENDER_TEST
int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
  InitWindow(1152, 720, "AeroFlow  |  Airport & Data Structures");
  if (!IsWindowReady())
    return 1;
  SetWindowMinSize(800, 500);
  SetExitKey(KEY_NULL);
  SetTargetFPS(60);
  setup();
  RenderTexture2D surface = LoadRenderTexture(W, H);
  SetTextureFilter(surface.texture, TEXTURE_FILTER_BILINEAR);
  while (!WindowShouldClose()) {
    float scale =
        fminf(GetScreenWidth() / (float)W, GetScreenHeight() / (float)H);
    if (scale <= 0) {
      WaitTime(.03);
      PollInputEvents();
      continue;
    }
    float x = (GetScreenWidth() - W * scale) / 2,
          y = (GetScreenHeight() - H * scale) / 2;
    mouse = V((GetMouseX() - x) / scale, (GetMouseY() - y) / scale);
    tap = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    BeginTextureMode(surface);
    ui(fminf(.1f, GetFrameTime()));
    EndTextureMode();
    SetMouseCursor(hot ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    BeginDrawing();
    ClearBackground(BG);
    DrawTexturePro(surface.texture, (Rectangle){0, 0, W, -H},
                   (Rectangle){x, y, W * scale, H * scale}, V(0, 0), 0, WHITE);
    EndDrawing();
  }
  UnloadRenderTexture(surface);
  shutdownApp();
  return 0;
}
#endif
