static void shot(const char *name) {
  screen(0);
  FILE *f = fopen(fmt("%s.ppm", name), "wb");
  assert(f);
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  for (int j = 0; j < H; j++)
    for (int i = 0; i < W; i++) {
      unsigned a = px[j][i];
      fputc(a >> 16, f);
      fputc(a >> 8, f);
      fputc(a, f);
    }
  fclose(f);
}
static void press(int x, int y) {
  pointer(x, y);
  down();
  screen(0);
  held = drag = 0;
  screen(0);
}
static void validate(void) {
  int seen[CAP] = {0}, n = 0;
  for (int i = sim.head; i; i = sim.f[i].next) {
    assert(i > 0 && i < CAP && sim.f[i].id[0] && !seen[i]);
    seen[i] = 1;
    n++;
    Flight f = sim.f[i];
    if (f.gate)
      assert(sim.gates[f.gate].flight == i);
  }
  for (int j = 1; j <= 6; j++)
    if (sim.gates[j].flight)
      assert(sim.f[sim.gates[j].flight].gate == j);
  for (int j = 0; j < 2; j++)
    if (sim.busy[j])
      assert(sim.f[sim.busy[j]].runway == j);
  int active = sim.in.n + sim.out.n + sim.urgent.n;
  for (int j = 1; j <= 6; j++)
    active += !!sim.gates[j].flight;
  active -= sim.out.n;
  assert(active == n);
}
int main(void) {
  initfonts();
  reset();
  buildlab();
  assert(steps == 50);
  validate();
  shot("airport");
  press(830, 115);
  assert(paused);
  press(690, 119);
  assert(guide == 0);
  nextguide();
  nextguide();
  assert(sim.gates[1].flight == lookup(&sim, "AI302"));
  shot("guide");
  for (int j = 2; j <= 5; j++) {
    nextguide();
    nextguide();
    validate();
  }
  assert(lookup(&sim, "EM101") && !lookup(&sim, "AI302"));
  nextguide();
  assert(!lookup(&sim, "EM101"));
  nextguide();
  assert(guide == -1 && paused);
  press(540, 115);
  assert(scroll == 660);
  screen(0);
  shot("queues");
  press(455, 455);
  assert(dialog == 2);
  keypress(1);
  keypress('X');
  keypress('1');
  keypress(13);
  assert(lookup(&sim, "X1"));
  undo();
  assert(!lookup(&sim, "X1"));
  add("EM101", "Pune", 1, 0, 0);
  int i = add("EM202", "Mumbai", 2, 0, 0);
  add("EM303", "Delhi", 2, 0, 0);
  assert(sim.urgent.a[0] == i);
  dispatch();
  assert(sim.urgent.n == 3);
  for (int j = 0; j < 50000; j++) {
    tick(.1);
    validate();
  }
  for (int j = 0; j < 35; j++)
    save("test");
  assert(depth == 30);
  reset();
  scroll = 0;
  press(675, 200);
  assert(dialog == 3);
  press(565, 330);
  assert(sim.weather == 1);
  press(850, 670);
  assert(review >= 0 && events[review % 100].s.weather == 0);
  press(840, 113);
  assert(review == -1);
  press(1160, 116);
  assert(sim.weather == 0);
  press(55, 198);
  assert(flat);
  press(55, 198);
  assert(!flat);
  reset();
  night = 1;
  camera(1);
  shot("night");
  night = 0;
  camera(0);
  sim.weather = 1;
  shot("rain");
  flat = 1;
  shot("map");
  flat = 0;
  for (int j = 0; j < 5; j++) {
    page = 1;
    topic = j;
    frame = 2;
    shot(fmt("lesson%d", j));
  }
  change(3);
  for (frame = 0; frame < 50; frame++)
    screen(0);
  frame = 49;
  shot("lab");
  change(2);
  shot("log");
  change(1);
  live = 1;
  shot("live");
  puts("AeroFlow tests passed");
  return 0;
}
