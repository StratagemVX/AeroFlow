#include "../airport.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Engine e;
static void fullAndWrap(int priority) {
  init(&e);
  for (int i = 0; i < CAP; i++) {
    char id[20];
    snprintf(id, sizeof id, "AI%d", i);
    assert(request(&e, id, priority) == i + 1);
  }
  assert(!request(&e, "OVERFLOW", 2) && valid(&e.a));
  assert(dispatch(&e) && dispatch(&e) && !dispatch(&e));
  assert(e.a.busy[0] == 1 && e.a.busy[1] == 2);
  assert(e.a.free.front == 0 && e.a.free.rear == 0 && !e.a.free.count);
  bool full = false;
  for (int i = 0; i < 12000 && e.a.active; i++) {
    tick(&e, .1f);
    assert(valid(&e.a));
    int n = 0;
    for (int g = 1; g <= GATES; g++)
      n += !!e.a.gate[g].occupant;
    if (n == GATES)
      full = true;
  }
  assert((!priority || full) && e.a.completed == CAP && e.a.head == 0 &&
         e.a.free.count == 2);
  assert(e.a.in.front == 0 && e.a.out.front == 0);
  assert(request(&e, "NEW", 0) == 1);
}
static void urgency(void) {
  init(&e);
  assert(!request(&e, "", 0) && !request(&e, "ABCDEFGHI", 0) &&
         !request(&e, "A!", 0));
  int routine = request(&e, "AI1", 0);
  assert(!request(&e, "AI1", 1) && e.undo.n == 1);
  int low = request(&e, "EM1", 1), first = request(&e, "EM2", 2),
      second = request(&e, "EM3", 2);
  assert(dispatch(&e) && e.a.busy[0] == first);
  assert(dispatch(&e) && e.a.busy[1] == second);
  assert(e.a.emergency.slot[0] == low && e.a.in.slot[0] == routine);
  assert(!dispatch(&e));
  assert(valid(&e.a));
  tick(&e, 15);
  assert(e.a.f[low].phase == LANDING && e.a.f[routine].phase == LANDING);
}
static void snapshots(void) {
  demo(&e);
  Airport a = e.a;
  assert(!restore(&e, false) && !restore(&e, true));
  assert(weather(&e, 2));
  tick(&e, 4);
  Airport b = e.a;
  assert(restore(&e, false) && !memcmp(&e.a, &a, sizeof a));
  assert(restore(&e, true) && !memcmp(&e.a, &b, sizeof b));
  assert(restore(&e, false));
  request(&e, "NEW", 2);
  assert(!restore(&e, true));
  for (int i = 0; i < 32; i++)
    assert(weather(&e, 1 + i % 2));
  for (int i = 0; i < MAX_UNDO; i++)
    assert(restore(&e, false));
  assert(!restore(&e, false) && valid(&e.a));
}
static void stress(void) {
  demo(&e);
  int ticket = 0;
  for (int j = 0; j < 50000; j++) {
    if (j % 79 == 0) {
      char id[20];
      snprintf(id, sizeof id, "X%d", ++ticket);
      request(&e, id, j % 3);
    }
    if (j % 173 == 0)
      weather(&e, j % 3);
    if (j % 257 == 0)
      restore(&e, false);
    if (j % 263 == 0)
      restore(&e, true);
    tick(&e, .2f);
    assert(valid(&e.a));
  }
  assert(e.count == HISTORY && eventAt(&e, HISTORY - 1) &&
         !eventAt(&e, HISTORY));
}
int main(void) {
  fullAndWrap(0);
  fullAndWrap(2);
  urgency();
  snapshots();
  stress();
  int n = 0;
  for (int j = 0; j < TOPICS; j++) {
    lesson(&e, (Topic)j);
    assert(valid(&e.a) && e.count >= 5);
    for (int k = 0; k < e.count; k++) {
      const Event *s = eventAt(&e, k);
      assert(s->topic == (Topic)j && *s->why && *s->code && *s->cost);
    }
    n += e.count;
  }
  printf("Passed 50,000 ticks, capacity, wrap, ties, undo/redo and %d teaching "
         "steps.\n",
         n);
}
