/* AeroFlow | C17
 * Compile main.c as a single translation unit. The headers below contain
 * the simulation, renderer and lessons shared by all three build targets.
 * platform.h selects the native window, WebAssembly adapter or C tests.
 * See README.md for the compiler flags for each target.
 */
#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "simulation.h"
#include "draw.h"
#include "airport.h"
#include "lessons.h"

static int held, page, dialog, field, priority, tab, answerflip, closed, limit;
static char input[3][24];
static void change(int p) {
  page = p;
  playing = live = scroll = 0;
  wide = 0;
}
static void openform(int d) {
  dialog = d;
  field = 0;
  priority = d == 2 ? 2 : d == 5 ? labpriority : 0;
  memset(input, 0, sizeof input);
  if (d == 5)
    for (int i = 0; i < 3; i++)
      strcpy(input[i], ids[i]);
  if (d == 1 || d == 2) {
    int n = 101;
    do {
      snprintf(input[0], 10, "%s%d", d == 1 ? "AF" : "EM", n++);
    } while (lookup(&sim, input[0]));
    strcpy(input[1], "Mumbai");
  }
}
static void submit(void) {
  if (dialog == 4) {
    reset();
    camera(0);
    night = flat = scroll = tab = 0;
  }
  if (dialog == 1 || dialog == 2) {
    if (strlen(input[0]) < 2 || !input[1][0] ||
        strspn(input[1], " ") == strlen(input[1]) || lookup(&sim, input[0])) {
      say("Use a unique ID and a city");
      return;
    }
    int free = 1;
    while (free < CAP && sim.f[free].id[0])
      free++;
    if (free == CAP) {
      say("All 95 flight records are occupied");
      return;
    }
    save(fmt("add %s", input[0]));
    add(input[0], input[1], priority, 0, 0);
    tab = 0;
    scroll = 0;
  }
  if (dialog == 5) {
    for (int i = 0; i < 3; i++)
      if (strlen(input[i]) < 2 || !strcmp(input[i], input[(i + 1) % 3])) {
        say("Use three different IDs of at least two characters");
        return;
      }
    for (int i = 0; i < 3; i++)
      strcpy(ids[i], input[i]);
    labpriority = priority;
    buildlab();
    frame = choice = 0;
  }
  dialog = 0;
}
static void popup(void) {
  int x = 414, y = 161;
  card(x, y, 492, 456);
  x += 28;
  text(x, y + 27, -25, INK,
       ((const char *[]){"", "Add arriving aircraft", "Emergency landing",
                         "Weather simulation", "Reset simulation?",
                         "Edit practice flights"})[dialog]);
  if (dialog == 3) {
    for (int i = 0; i < 3; i++)
      if (button(
              x, y + 90 + i * 68, 430,
              fmt("%s     /     %d s per operation", weather[i], 24 + 10 * i),
              sim.weather == i ? PALE : WHITE)) {
        int v = sim.weather;
        save("weather");
        sim.weather = i;
        record("Weather", "Change weather",
               "Rain and fog increase the time on the route.",
               "sim.weather = i;", weather[v], weather[i]);
        dialog = 0;
      }
  } else if (dialog == 4)
    para(x, y + 96, 408, 18, GRAY,
         "Restart the demo with the original aircraft and clear command "
         "history?");
  else {
    for (int i = 0; i < (dialog == 5 ? 3 : 2); i++) {
      int a = y + 72 + i * 80;
      text(x, a, -15, GRAY,
           dialog == 5 ? fmt("Flight %d", i + 1)
           : i         ? "Origin city"
                       : "Flight number");
      roundbox(x, a + 23, 431, 43, 7, field == i ? BLUE : EDGE);
      roundbox(x + 2, a + 25, 427, 39, 6, WHITE);
      text(x + 12, a + 34, 18, INK,
           fmt("%s%s", input[i], field == i ? "|" : ""));
      if (pressed && inside(x, a + 23, 431, 43)) {
        field = i;
        pressed = 0;
      }
    }
    if (dialog != 1) {
      text(x, y + 317, -14, GRAY, dialog == 5 ? "EM202" : "Priority");
      for (int i = 1; i <= 2; i++)
        if (button(x + 98 + (i - 1) * 163, y + 307, 155,
                   i == 1 ? "Urgent" : "Critical",
                   priority == i ? BLUE : WHITE))
          priority = i;
    }
  }
  if (btn(x, y + 388, 123, "Cancel"))
    dialog = 0;
  if (dialog && dialog != 3 &&
      button(x + 151, y + 388, 278,
             dialog == 1   ? "Add aircraft"
             : dialog == 2 ? "Request landing"
             : dialog == 4 ? "Reset"
                           : "Run examples",
             BLUE))
    submit();
}
static void keypress(int k) {
  if (k == 27) {
    dialog = wide = 0;
    return;
  }
  if (!dialog) {
    if (k == ' ' && page == 0 && guide < 0) {
      paused = !paused;
      review = -1;
    }
    if (k == '+')
      zoom = fmin(5, zoom * 1.2);
    if (k == '-')
      zoom = fmax(.55, zoom / 1.2);
    return;
  }
  if (k == 13) {
    submit();
    return;
  }
  if (dialog > 2 && dialog != 5)
    return;
  if (k == 9) {
    field = (field + 1) % (dialog == 5 ? 3 : 2);
    return;
  }
  char *s = input[field];
  int n = strlen(s), city = field == 1 && dialog != 5;
  if (k == 8 && n)
    s[n - 1] = 0;
  if (k == 1)
    *s = 0;
  if (k >= 32 && k < 127 && n < (city ? 22 : 8) &&
      (city ? (isalpha(k) || k == ' ') : isalnum(k))) {
    s[n] = city ? k : toupper(k);
    s[n + 1] = 0;
  }
}
static void chain(int x, int y, int w, const char *s) {
  int start = x;
  const char *p;
  int n = 0;
  do {
    p = strstr(s, " > ");
    int len = p ? (int)(p - s) : (int)strlen(s);
    const char *part = fmt("%.*s", len, s);
    int width = min2(w, tw(-14, part) + 20);
    if (x + width > start + w) {
      x = start;
      y += 31;
      if (++n > 1) {
        text(start + w - 19, y - 24, -14, BLUE, "...");
        return;
      }
    }
    roundbox(x, y, width, 26, 6, p ? PALE : BLUE);
    text(x + 9, y + 6, -14, p ? 0x264a7a : WHITE, part);
    x += width;
    if (p) {
      if (x + 17 < start + w)
        text(x + 4, y + 5, -14, GRAY, ">");
      x += 18;
      s = p + 3;
    }
  } while (p);
}
static void instructions(int x, int y, int width, const char *code) {
  roundbox(x, y, width, 77, 10, INK);
  text(x + 14, y + 11, -13, 0xaec8de, "C   /   current instruction");
  para(x + 14, y + 35, width - 24, 15, 0x8ff9e7, code);
}
static void steptrace(void) {
  if (review >= 0 && review < total - 1) {
    review++;
    return;
  }
  review = -1;
  paused = 1;
  int old = total;
  for (int j = 0; j < 1800 && total == old; j++)
    tick(.05);
  if (total > old)
    review = old;
}
static const char *titles[] = {"Join the line",      "Choose a runway",
                               "Park at A1",         "Ready to leave",
                               "Take off",           "Emergency landing",
                               "Go back one command"};
static void mapview(State *s) {
  int w = wide ? 1284 : 774, h = wide ? 596 : 407;
  card(18, 169, w, 539);
  drawfield(s, w, h);
  if (btn(31, 182, 95, flat ? "Show 3D" : "2D map")) {
    flat = !flat;
    camera(0);
  }
  if (!flat && btn(w - 247, 182, 79, night ? "Day" : "Night"))
    night = !night;
  if (button(w - 161, 182, 162,
             fmt("%s  %d C   v", weather[s->weather],
                 (int[]){26, 21, 18}[s->weather]),
             WHITE) &&
      guide < 0 && review < 0)
    openform(3);
  if (!flat) {
    roundbox(31, h + 108, 320, 49, 10, INK);
    for (int m = 0; m < 4; m++) {
      if (button(37 + m * 78, h + 114, 76,
                 ((const char *[]){"Overview", "Follow", "Tower", "Gates"})[m],
                 mode == m ? WHITE : INK)) {
        camera(m);
        if (m == 1)
          focus = s->busy[focus == s->busy[0] ? 1 : 0];
      }
    }
  }
  if (btn(w - 39, h + 26, 42, "+"))
    zoom = fmin(5, zoom * 1.2);
  if (btn(w - 39, h + 72, 42, "-"))
    zoom = fmax(.55, zoom / 1.2);
  if (btn(w - 39, h + 118, 42, wide ? "Close" : "[ ]")) {
    wide = !wide;
    scroll = 0;
  }
  if (pressed && held && inside(18, 169, w, h)) {
    drag = 1;
    lastx = mx;
    lasty = my;
    pressed = 0;
  }
  if (w > 800)
    return;
  for (int r = 0; r < 2; r++) {
    Flight *f = &s->f[s->busy[r]];
    int y = 595 + r * 34;
    Color k = colors[f->state];
    text(33, y, -14, k,
         s->busy[r] ? fmt("%s   %s", f->id, status[f->state])
                    : fmt("%s   Free", rw[r]));
    roundbox(180, y + 5, 449, 7, 3, EDGE);
    roundbox(180, y + 5, 449 * fmin(1, f->p), 7, 3, k);
    text(656, y, -14, k, fmt("p = %.4f", f->p));
  }
  for (int i = 0; i < 4; i++) {
    Color k = (Color[]){BLUE, ORANGE, GREEN, RED}[i];
    roundbox(34 + i * 102, 681, 10, 10, 5, k);
    text(49 + i * 102, 679, 13, GRAY,
         ((const char *[]){"Arriving", "Departing", "Parked", "Emergency"})[i]);
  }
  text(523, 679, 13, GRAY,
       flat ? "Drag to pan" : "Drag to rotate   /   Scroll to zoom");
}
static void panel(int index) {
  card(810, 169, 492, 539);
  int x = 831;
  if (guide >= 0) {
    text(x, 197, -18, BLUE, fmt("Flight guide    %d of 7", guide + 1));
    if (btn(1203, 186, 79, "Exit")) {
      exitguide();
      camera(0);
      return;
    }
    for (int j = 0; j < 7; j++)
      roundbox(x + 64 * j, 243, 58, 5, 2, j <= guide ? BLUE : EDGE);
    text(x, 279, -27, INK, titles[guide]);
    para(x, 331, 442, 18, GRAY,
         ((const char *[]){
             "AI302 from Mumbai arrived first. The arrival queue keeps it "
             "ahead of 6E215 from Delhi.",
             "AI302 gets runway 09L and reserves gate A1. The next check "
             "starts at 27L.",
             "AI302 taxis to A1. Watch the runway become free. Its aircraft "
             "record stays in the list.",
             "After 32 seconds at the gate, AI302 joins the departure queue.",
             "Follow AI302 on 27L. After takeoff, free gate A1 and unlink the "
             "aircraft.",
             "EM101 has critical priority. It goes ahead of the routine "
             "arrival 6E215.",
             "Undo restores the last snapshot. EM101 disappears and 6E215 is "
             "still waiting."})[guide]);
    chain(x, 449, 441,
          guide == 0   ? "AI302 > 6E215"
          : guide == 5 ? "EM101 > 6E215"
          : guide == 6 ? "6E215"
          : guide == 1 ? "09L > 27L next"
          : guide == 2 ? "A1 reserved > A2 free"
          : guide == 3 ? "AI302 > Takeoff"
                       : "AI302 > 27L");
    para(x, 515, 440, -17, BLUE,
         ((const char *[]){"Queue   /   First in, first out",
                           "Circular queue   /   Rotate the next check",
                           "Linked list   /   Keep the gate record",
                           "Queue   /   Join at the rear",
                           "Linked list   /   Release and unlink",
                           "Priority queue   /   Highest urgency first",
                           "Stack   /   Last saved, first restored"})[guide]);
    if (button(
            x, 591, 449,
            anim ? "Skip animation"
                 : ((const char *[]){"Clear AI302 to land", "Taxi to the gate",
                                     "Finish turnaround", "Clear takeoff",
                                     "Request emergency", "Undo emergency",
                                     "Finish guide"})[guide],
            BLUE)) {
      nextguide();
      if (guide >= 0) {
        camera((int[]){0, 1, 1, 3, 1, 1, 0}[guide]);
        focus = lookup(&sim, guide == 5 ? "EM101" : "AI302");
      } else
        camera(0);
    }
    if (btn(x, 644, 449, "See data structures")) {
      change(1);
      live = 1;
    }
    return;
  }
  Event *e = &events[index % 100];
  text(x, 193, -18, BLUE, e->type);
  text(1105, 195, -14, GRAY, fmt("#%d   %s", index + 1, clockstr(e->s.t)));
  rect(x, 229, 449, 1, EDGE);
  text(x, 249, -22, INK, e->title);
  para(x, 288, 445, 16, GRAY, e->explain);
  text(x, 375, -14, INK, "Before");
  chain(x, 400, 444, e->before);
  text(x, 471, -14, INK, "After");
  chain(x, 495, 444, e->after);
  instructions(x, 565, 449, e->code);
  if (btn(x, 655, 94, "Back")) {
    paused = 1;
    review = max2(max2(0, total - 100), index - 1);
  }
  if (btn(x + 187, 655, 102,
          review >= 0 ? "Go live"
          : paused    ? "Resume"
                      : "Pause")) {
    paused = review < 0 ? !paused : 0;
    review = -1;
  }
  if (button(x + 298, 655, 151, "Next step  >", BLUE))
    steptrace();
}

static void dashboard(State *s, int index) {
  text(20, 91, -29, INK, guide < 0 ? "Airport & DSA" : "Flight AI302");
  text(20, 132, 15, GRAY,
       "Watch a flight, then step through the C code that moves it.");
  if (guide < 0) {
    if (!wide && btn(485, 100, 149, "Flight queues"))
      scroll = 660;
    if (button(646, 100, 117, "Flight guide", PALE)) {
      startguide();
      camera(0);
      flat = 0;
      return;
    }
    if (button(772, 100, 104,
               review >= 0 ? "Go live"
               : paused    ? "Resume"
                           : "Pause",
               BLUE)) {
      paused = review < 0 ? !paused : 0;
      review = -1;
    }
    for (int j = 1; j <= 4; j *= 2)
      if (button(890 + (j == 4 ? 2 : j - 1) * 55, 100, 52, fmt("%dx", j),
                 speed == j ? PALE : WHITE))
        speed = j;
    if (btn(1063, 100, 68, "+5 s") && review < 0) {
      paused = 1;
      save("step");
      advance(5);
    }
    if (btn(1140, 100, 72, "Undo") && review < 0)
      undo();
    if (btn(1221, 100, 79, "Reset"))
      openform(4);
  }
  mapview(s);
  if (wide)
    return;
  panel(index);
  card(18, 726, 1284, 123);
  text(38, 741, -17, INK, "Operation history");
  text(1080, 742, 14, GRAY,
       review >= 0 ? "Reviewing a saved moment"
       : paused    ? "Paused at latest step"
                   : "Following live events");
  for (int i = max2(0, index - 6), j = 0; i <= index; i++, j++) {
    Event *e = &events[i % 100];
    int x = 37 + 179 * j;
    roundbox(x, 773, 170, 60, 8, i == index ? PALE : BG);
    text(x + 8, 782, -13, GRAY, fmt("#%d   %s", i + 1, clockstr(e->s.t)));
    int size = -14;
    while (size < -10 && tw(size, e->title) > 155)
      size++;
    text(x + 8, 807, size, BLUE, e->title);
    if (pressed && guide < 0 && inside(x, 773, 170, 60)) {
      review = i;
      paused = 1;
      pressed = 0;
    }
  }
  int count = 0, n = 0;
  double sum = 0;
  for (int i = s->head; i; i = s->f[i].next) {
    count++;
    if (s->f[i].state == OUT || s->f[i].state == WAIT) {
      n++;
      sum += s->t - s->f[i].since;
    }
  }
  for (int j = 0; j < 4; j++) {
    int x = 18 + j * 325;
    card(x, 869, 308, 86);
    roundbox(x + 15, 888, 47, 47, 11, PALE);
    center(x + 39, 911, -22, (Color[]){BLUE, GREEN, ORANGE, 0x7845d5}[j],
           (const char *[]){"#", "IN", "UP", "T"}[j]);
    text(x + 78, 884, 15, GRAY,
         (const char *[]){"Active aircraft", "Arrival queue", "Departure queue",
                          "Avg. wait time"}[j]);
    text(x + 78, 911, -24, INK,
         j == 3 ? waitstr(n ? sum / n : 0)
                : fmt("%d", j == 0   ? count
                            : j == 1 ? s->in.n + s->urgent.n
                                     : s->out.n));
  }
  int len = tab ? s->out.n : s->urgent.n + s->in.n,
      hh = max2(540, 267 + len * 61);
  limit = 990 + hh - H;
  card(18, 974, 630, hh);
  text(40, 999, -20, INK, "Flight queues");
  if (button(38, 1040, 286, fmt("Arrivals  %d", s->in.n + s->urgent.n),
             !tab ? PALE : WHITE))
    tab = 0;
  if (button(332, 1040, 290, fmt("Departures  %d", s->out.n),
             tab ? PALE : WHITE))
    tab = 1;
  if (guide < 0 && review < 0) {
    if (button(39, 1095, 280, "+  Add aircraft", BLUE))
      openform(1);
    if (button(331, 1095, 292, "Emergency landing", 0xffeff1))
      openform(2);
  }
  for (int j = 0; j < len; j++) {
    int id = tab               ? s->out.a[j]
             : j < s->urgent.n ? s->urgent.a[j]
                               : s->in.a[j - s->urgent.n];
    Flight *f = &s->f[id];
    int y = 1157 + j * 61;
    text(51, y, -17, INK, f->id);
    text(51, y + 22, 15, GRAY, f->city);
    text(430, y, -16, INK, waitstr(s->t - f->since));
    text(530, y, -15, f->priority ? RED : GRAY,
         f->priority == 2 ? "Critical"
         : f->priority    ? "Urgent"
                          : status[f->state]);
    rect(38, y + 50, 585, 1, EDGE);
  }
  if (!len)
    text(51, 1170, 16, GRAY, "No flights waiting.");
  card(666, 974, 636, 540);
  text(689, 999, -20, INK, "Runway status");
  if (btn(1152, 989, 128, "Activity log"))
    change(2);
  for (int i = 0; i < 2; i++) {
    Flight *f = &s->f[s->busy[i]];
    text(689, 1054 + i * 48, -16, INK, i ? "09R / 27L" : "09L / 27R");
    text(991, 1054 + i * 48, 17, GRAY,
         *f->id ? fmt("%s  /  %s  /  A%d", f->id, status[f->state], f->gate)
                : "Free");
  }
  text(689, 1163, -18, INK, "Parking gates");
  for (int i = 1; i <= 6; i++) {
    int x = 690 + 98 * (i - 1);
    roundbox(x, 1203, 91, 67, 9, PALE);
    center(x + 45, 1220, -15, BLUE, fmt("A%d", i));
    center(x + 45, 1250, -14, INK,
           s->gates[i].flight ? s->f[s->gates[i].flight].id : "Free");
  }
  text(689, 1312, -19, INK, "New to data structures?");
  para(689, 1352, 560, 17, GRAY,
       "Follow the queue, then see how a flight card stays in the linked list "
       "until takeoff. Use Next step to inspect a single change.");
  if (button(689, 1446, 243, "Practice all five concepts", PALE))
    change(1);
  if (btn(945, 1446, 171, "C code lab")) {
    change(3);
    frame = 0;
  }
}
static void study(State *s, int index) {
  int labmode = page == 3;
  text(20, 89, -29, INK, labmode ? "AeroFlow / C code lab" : "DSA Visualizer");
  text(20, 132, 15, GRAY,
       labmode ? "Follow 50 small operations. Change the flight IDs to run "
                 "your own example."
               : "Data structures and algorithms   /   Practice examples");
  if (btn(1100, 93, 194, guide < 0 ? "Open simulator" : "Back to guide")) {
    change(0);
    return;
  }
  for (int i = 0; i < 5; i++)
    if (button(19 + i * 164, 168, 155, lessons[i].name,
               topic == i && !live && !labmode ? BLUE : WHITE)) {
      change(1);
      topic = i;
      frame = choice = detail = 0;
      answerflip = 1 - answerflip;
      return;
    }
  if (button(1058, 168, 116, "Live airport", live ? BLUE : WHITE)) {
    change(1);
    live = 1;
    return;
  }
  if (btn(1182, 168, 116, labmode ? "Edit values" : "C code lab")) {
    if (labmode)
      openform(5);
    else {
      change(3);
      frame = 0;
      choice = 0;
    }
    return;
  }
  if (live) {
    limit = 630;
    for (int j = 0; j < 6; j++) {
      int y = 230 + 182 * j;
      card(18, y, 1284, 166);
      text(45, y + 19, -21, INK,
           ((const char *[]){"Arrival queue", "Priority queue",
                             "Departure queue", "Linked list", "Undo stack",
                             "Circular runway rotation"})[j]);
      const char *str = "";
      if (j < 4)
        str = order(s, j == 0   ? &s->in
                       : j == 1 ? &s->urgent
                       : j == 2 ? &s->out
                                : NULL);
      if (j == 4) {
        Event *history = &events[index % 100];
        int count = review < 0 ? depth : history->saved;
        char *v = fmt("%s", "");
        for (int i = count - 1; i >= 0; i--) {
          if (i < count - 1)
            strcat(v, " > ");
          strcat(v, review < 0 ? labels[i] : history->commands[i]);
          if (strlen(v) > 950)
            break;
        }
        str = count ? v : "Empty";
      }
      if (j == 5)
        str = fmt("Check %s > %s  %s > %s  %s", rw[s->turn], rw[0],
                  s->busy[0] ? s->f[s->busy[0]].id : "Free", rw[1],
                  s->busy[1] ? s->f[s->busy[1]].id : "Free");
      chain(45, y + 60, 1200, str);
      text(45, y + 125, 16, GRAY, lessons[(int[]){0, 1, 0, 2, 3, 4}[j]].rule);
    }
    if (guide < 0 && button(31, 1350, 196, "Next step", BLUE))
      steptrace();
    text(255, 1359, -18, BLUE, events[index % 100].title);
    return;
  }
  int n = labmode ? 50 : (int[]){5, 5, 5, 4, 5}[topic];
  frame = min2(n - 1, frame);
  Step *r = &lab[(labmode ? 0 : starts[topic]) + frame];
  Lesson l = lessons[topic];
  card(18, 226, 825, 510);
  card(859, 226, 442, 510);
  text(42, 249, -22, INK, labmode ? "Trace the values" : l.goal);
  text(671, 251, -16, GRAY, fmt("Step %d of %d", frame + 1, n));
  rect(19, 297, 823, 118, INK);
  rect(59, 345, 731, 48, 0x375068);
  text(78, 360, -16, WHITE, "09L");
  for (int j = 0; j < 20; j++)
    rect(135 + j * 31, 369, 16, 2, WHITE);
  cs = ct = scale = st = 1;
  sn = ox = oz = 0;
  cx = 163 + frame * 519 / (n - 1) + sin(studytime * 3) * 12;
  cy = 369;
  jet(0, 0, 0, 0, 0x3bc5ff);
  text(47, 441, -17, GRAY, "Before");
  chain(45, 467, 760, r->old);
  text(47, 526, -17, BLUE, "After");
  chain(45, 553, 760, r->now);
  rect(42, 636, 770, 4, EDGE);
  rect(42, 636, (frame + 1) * 770 / n, 4, BLUE);
  if (btn(42, 668, 92, "Restart"))
    frame = playing = 0;
  if (btn(142, 668, 92, "Back")) {
    frame = max2(0, frame - 1);
    playing = 0;
  }
  if (btn(540, 668, 108, playing ? "Pause" : "Play")) {
    playing = !playing;
    studytime = 0;
    if (frame == n - 1)
      frame = 0;
  }
  if (button(661, 668, 150, frame == n - 1 ? "Restart" : "Next step", BLUE)) {
    frame = (frame + 1) % n;
    playing = 0;
  }
  text(881, 256, -18, BLUE, labmode ? "What changed?" : l.rule);
  para(881, 305, 394, 18, INK, r->why);
  instructions(881, 409, 397, r->code);
  if (labmode) {
    para(881, 521, 390, 17, GRAY,
         "Each example starts with the values shown on the left. An arrow "
         "leads to the next item. Use Edit values to change flight IDs or "
         "emergency priority.");
    if (btn(881, 656, 172, "Edit values"))
      openform(5);
    return;
  }
  para(881, 509, 388, 16, GRAY, l.why);
  if (btn(881, 640, 222, "How much work?"))
    detail = !detail;
  if (detail)
    para(881, 687, 390, 15, BLUE, l.cost);
  limit = 180;
  card(18, 758, 825, 250);
  card(859, 758, 442, 250);
  text(41, 780, -21, INK, "What if we chose differently?");
  para(41, 827, 759, 18, GRAY, l.alt);
  roundbox(42, 910, 761, 58, 9, PALE);
  text(63, 931, -17, BLUE, l.rule);
  text(881, 780, -20, INK, "Predict the result");
  para(881, 824, 390, 16, GRAY,
       topic == 0
           ? fmt("Which routine flight goes first, %s or %s?", ids[0], ids[2])
       : topic == 2 ? fmt("After removing %s, who follows %s?", ids[1], ids[0])
                    : l.question);
  const char *yes = topic == 0   ? ids[0]
                    : topic == 2 ? ids[2]
                                 : l.yes,
             *no = topic == 0   ? ids[2]
                   : topic == 2 ? ids[1]
                                : l.no;
  for (int j = 0; j < 2; j++)
    if (btn(883 + 184 * j, 891, 170, j == answerflip ? yes : no))
      choice = j == answerflip ? 1 : 2;
  if (choice)
    text(882, 958, -16, choice == 1 ? GREEN : RED,
         choice == 1 ? "Correct. Try the next example."
                     : "Try again. Follow the highlighted rule.");
}
static void screen(double dt) {
  if (dialog == 0) {
    if (guide >= 0 && anim) {
      double t = fmin(target - sim.t, dt * (guide == 3 ? 9 : 3));
      advance(t);
      if (target - sim.t < .0001)
        anim = 0;
    }
    if (guide < 0 && !paused && (page == 0 || live || page == 2))
      advance(dt * speed);
    studytime += dt;
    if (playing && studytime >= 5) {
      int n = page == 3 ? 50 : (int[]){5, 5, 5, 4, 5}[topic];
      frame = min2(frame + 1, n - 1);
      if (frame == n - 1)
        playing = 0;
      studytime = 0;
    }
  }
  if (dialog)
    wheel = 0;
  if (wheel) {
    if (page == 0 && inside(18, 169, wide ? 1284 : 774, wide ? 596 : 407) &&
        !dialog)
      zoom = clamp(zoom * pow(1.12, wheel), .55, 5);
    else
      scroll -= wheel * 88;
    wheel = 0;
  }
  scroll = max2(0, min2(scroll, limit));
  offset = 0;
  rect(0, 0, W, H, BG);
  int click = dialog ? pressed : 0;
  if (dialog)
    pressed = 0;
  int index = review < 0 ? total - 1 : review;
  State *s = review < 0 ? &sim : &events[index % 100].s;
  rect(0, 0, W, 70, WHITE);
  rect(0, 69, W, 1, EDGE);
  P logo[] = {{18, 39}, {55, 17}, {42, 52}, {35, 38}, {47, 26}, {30, 40}};
  poly(logo, 6, BLUE);
  text(67, 23, -24, INK, "AeroFlow");
  for (int i = 0; i < 3; i++) {
    int x = 231 + i * 166;
    if (button(x, 16, 153,
               (const char *[]){"Live simulator", "DSA Visualizer",
                                "Activity log"}[i],
               WHITE)) {
      change(i);
      frame = choice = 0;
    }
    if (page == i)
      rect(x, 66, 153, 4, BLUE);
  }
  if (btn(752, 16, 112, "C code lab")) {
    change(3);
    frame = 0;
  }
  text(954, 26, -16, paused ? GRAY : GREEN,
       review >= 0                         ? "Review"
       : page == 3 || (page == 1 && !live) ? "Practice"
       : paused                            ? "Paused"
                                           : "Running");
  text(1149, 25, -17, INK, clockstr(s->t));
  top = 70;
  offset = scroll;
  limit = 0;
  if (page == 0)
    dashboard(s, index);
  else if (page == 2) {
    text(21, 93, -29, INK, "Activity log");
    limit = max2(0, 170 + min2(100, total) * 76 - H);
    for (int j = 0; j < min2(100, total); j++) {
      int k = total - 1 - j, y = 150 + j * 76;
      if (y + 70 < offset || y > H + offset)
        continue;
      Event *e = &events[k % 100];
      card(18, y, 1284, 69);
      text(36, y + 26, -15, GRAY, clockstr(e->s.t));
      text(210, y + 26, -16, BLUE, e->type);
      text(426, y + 26, -16, INK, e->title);
      text(773, y + 26, 15, GRAY, e->code);
      if (guide < 0 && btn(1201, y + 16, 81, "View")) {
        change(0);
        review = k;
        paused = 1;
      }
    }
  } else
    study(s, index);
  offset = top = 0;
  if (limit > 0) {
    rect(W - 8, 70, 8, H - 70, EDGE);
    roundbox(W - 8, 70 + (H - 70) * scroll / (H - 70 + limit), 8,
             (H - 70) * (H - 70) / (H - 70 + limit), 4, 0x92a8bf);
  }
  if (dialog) {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++)
        px[y][x] = blend(px[y][x], INK, 96);
    pressed = click && pressed == 0 ? click : 0;
    if (!click)
      pressed = 0;
    popup();
  }
  if (timeout > 0) {
    timeout -= dt;
    roundbox(390, 778, 540, 52, 10, INK);
    center(660, 804, -16, WHITE, notice);
  }
  pressed = 0;
}
static void pointer(int x, int y) {
  mx = x;
  my = y;
  if (drag == 2) {
    scroll = (int)clamp((double)(y - 70) * limit / (H - 70), 0, limit);
    return;
  }
  if (drag) {
    if (flat) {
      panx -= (mx - lastx) / scale;
      panz -= (my - lasty) / scale;
    } else {
      yaw += (mx - lastx) * .007;
      tilt = clamp(tilt + (my - lasty) * .007, .18, 1.55);
    }
    lastx = mx;
    lasty = my;
  }
}
static void down(void) {
  held = 1;
  if (mx > W - 16 && !dialog && limit) {
    drag = 2;
    pointer(mx, my);
  } else
    pressed = 1;
}
#include "platform.h"
