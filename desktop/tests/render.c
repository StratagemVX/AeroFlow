#define AEROFLOW_RENDER_TEST
#include "../main.c"
static void draw(int x, int y, float dt, const char *name) {
  mouse = V(x, y);
  tap = x >= 0;
  BeginDrawing();
  ui(dt);
  EndDrawing();
  if (name)
    TakeScreenshot(TextFormat("%s.png", name));
}
int main(void) {
  InitWindow(W, H, "AeroFlow render test");
  setup();
  draw(-1, -1, 0, "airport");
  draw(600, 120, 0, NULL);
  assert(paused);
  draw(1160, 720, 0, NULL);
  assert(modal && level == 2);
  strcpy(entry, "EM202");
  draw(750, 600, 0, NULL);
  assert(!modal && world.a.emergency.count == 1);
  draw(895, 122, 0, NULL);
  assert(!world.a.emergency.count);
  draw(990, 122, 0, NULL);
  assert(world.a.emergency.count);
  // Keep both lanes occupied while we demonstrate a stable five-node heap.
  assert(request(&world, "EM101", 1));
  assert(request(&world, "EM303", 2));
  assert(request(&world, "EM404", 1));
  assert(request(&world, "EM505", 1));
  assert(world.a.emergency.count == 5 && valid(&world.a));
  draw(604, 47, 0, NULL);
  assert(mode == VIS);
  draw(700, 184, 1, "live");
  assert(topic == HEAP);
  draw(882, 44, 0, NULL);
  assert(mode == STUDY);
  for (int j = 0; j < TOPICS; j++) {
    selectTopic((Topic)j);
    assert(lab.count > 1);
    draw(1275, 124, 0, NULL);
    assert(quiz);
    draw(450 + 319 * questions[j].answer, 445, 0, NULL);
    assert(choice == questions[j].answer);
    draw(-1, -1, 0, j == 2 ? "quiz" : NULL);
    draw(852, 637, 0, NULL);
    assert(!quiz);
    for (int i = 0; i < lab.count; i++) {
      assert(step == i);
      draw(-1, -1, .38f, NULL);
      char label[48];
      snprintf(label, sizeof label, "topic-%d-%d", j, i);
      draw(-1, -1, .6f, label);
      if (i + 1 < lab.count)
        draw(1130, 820, 0, NULL);
    }
    draw(860, 820, 0, NULL);
    assert(step == lab.count - 2);
    draw(742, 820, 0, NULL);
    assert(!step);
  }
  draw(365, 44, 0, NULL);
  assert(world.a.emergency.count == 5 && mode == SIM);
  draw(705, 205, 0, NULL);
  assert(world.a.weather == 1);
  draw(930, 205, 0, NULL);
  assert(night);
  draw(-1, -1, 0, "rain");
  init(&world);
  for (int i = 0; i < CAP; i++)
    assert(request(&world, fmt("TEST%04d", i), 2));
  changeMode(VIS);
  selectTopic(HEAP);
  draw(813, 274, 0, NULL);
  assert(offsetPage == 1);
  draw(-1, -1, 1, "overflow");
  selectTopic(LIST);
  draw(-1, -1, 1, NULL);
  selectTopic(STACK);
  draw(-1, -1, 1, NULL);
  shutdownApp();
  return 0;
}
