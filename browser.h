#define EXPORT __attribute__((visibility("default")))
EXPORT void *allocate(int bytes) { return malloc(bytes); }
EXPORT void start(unsigned char *regular, unsigned char *bold) {
  stbtt_InitFont(&fonts[0], regular, 0);
  stbtt_InitFont(&fonts[1], bold, 0);
  reset();
  buildlab();
}
EXPORT void mouse(int kind, int x, int y, int delta) {
  pointer(x, y);
  if (kind == 1)
    down();
  if (kind == 2)
    held = drag = 0;
  wheel += delta;
}
EXPORT void key(int k) { keypress(k); }
EXPORT Color *render(double dt) {
  screen(dt);
  for (int j = 0; j < H; j++)
    for (int i = 0; i < W; i++) {
      unsigned c = px[j][i];
      px[j][i] =
          0xff000000 | (c & 0xff00) | (c << 16 & 0xff0000) | (c >> 16 & 255);
    }
  return &px[0][0];
}
EXPORT int info(int n) {
  int values[] = {page,     dialog,      field,
                  scroll,   limit,       paused,
                  guide,    anim,        frame,
                  topic,    live,        review,
                  depth,    sim.weather, mode,
                  flat,     night,       wide,
                  speed,    choice,      detail,
                  total,    playing,     sim.urgent.n,
                  sim.in.n, sim.out.n,   (int)(zoom * 100),
                  tab,      labpriority, (int)sim.t};
  return n >= 0 && n < LEN(values) ? values[n] : -1;
}
EXPORT void movePage(int delta) {
  if (!dialog)
    scroll = max2(0, min2(limit, scroll + delta));
}
EXPORT int editing(void) { return dialog == 1 || dialog == 2 || dialog == 5; }
EXPORT char *entry(void) { return input[field]; }
