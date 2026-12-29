// Slot zero is the end of a list. Using indices makes a State copy independent.
#define CAP 96
#define LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))
enum { WAIT, LAND, PARK, OUT, TAKE };
typedef struct {
  char id[10], city[24];
  int next, gate, runway, state, priority;
  double since, ready, p;
} Flight;
typedef struct {
  int flight, next;
} Gate;
typedef struct {
  int a[CAP], n;
} Queue;
typedef struct {
  Flight f[CAP];
  Gate gates[7];
  int head, busy[2], turn, weather, serial, preferOut;
  Queue in, out, urgent;
  double t, arrival;
} State;
typedef struct {
  State s;
  int saved;
  char commands[30][42];
  char title[84], type[36], explain[200], code[128], before[1024], after[1024];
} Event;
static State sim, stack[30];
static Event events[100];
static int total, depth, review = -1, paused, speed = 1, guide = -1, anim;
static char labels[30][42], notice[120];
static double timeout;
static const char *weather[] = {"Clear", "Rain", "Fog"}, *rw[] = {"09L", "27L"},
                  *status[] = {"Waiting", "Landing", "Parked", "Ready",
                               "Takeoff"};
static char *fmt(const char *s, ...) {
  static char data[64][1200];
  static unsigned n;
  char *v = data[n++ % 64];
  va_list args;
  va_start(args, s);
  vsnprintf(v, 1200, s, args);
  va_end(args);
  return v;
}
static void say(const char *s) {
  snprintf(notice, sizeof notice, "%s", s);
  timeout = 3;
}
static char *clockstr(double t) {
  int n = (int)t;
  return fmt("%02d:%02d:%02d IST", (10 + n / 3600) % 24, n / 60 % 60, n % 60);
}
static char *waitstr(double t) {
  return fmt("%02d:%02d", (int)t / 60, (int)t % 60);
}
static int lookup(State *s, const char *id) {
  for (int i = s->head; i; i = s->f[i].next)
    if (!strcmp(s->f[i].id, id))
      return i;
  return 0;
}
static int freegate(State *s) {
  for (int i = 1; i; i = s->gates[i].next)
    if (!s->gates[i].flight)
      return i;
  return 0;
}
static char *order(State *s, Queue *q) {
  char *v = fmt("%s", "");
  int n = 0;
  for (int i = q ? (q->n ? q->a[0] : 0) : s->head; i;
       i = q ? (n < q->n ? q->a[n] : 0) : s->f[i].next) {
    if (n)
      strcat(v, " > ");
    strcat(v, s->f[i].id);
    n++;
    if (n == 32) {
      strcat(v, " ...");
      break;
    }
  }
  return n ? v : "Empty";
}
static void record(const char *type, const char *title, const char *explain,
                   const char *code, const char *before, const char *after) {
  Event *e = &events[total++ % 100];
  e->s = sim;
  e->saved = depth;
  memcpy(e->commands, labels, sizeof labels);
#define COPY(k, v) snprintf(e->k, sizeof e->k, "%s", v)
  COPY(type, type);
  COPY(title, title);
  COPY(explain, explain);
  COPY(code, code);
  COPY(before, before);
  COPY(after, after);
#undef COPY
}
static void save(const char *label) {
  if (depth == 30) {
    memmove(stack, stack + 1, sizeof(State) * 29);
    memmove(labels, labels + 1, sizeof labels[0] * 29);
    depth--;
  }
  stack[depth] = sim;
  snprintf(labels[depth], 42, "%s", label);
  depth++;
  record("Stack", fmt("Save %s", label),
         "Save a copy before changing the airport. Undo takes the newest copy "
         "first.",
         "stack[depth++] = sim;", fmt("%d saved", depth - 1),
         fmt("%d saved", depth));
}
static void undo(void) {
  if (!depth) {
    say("No saved commands");
    return;
  }
  sim = stack[--depth];
  paused = 1;
  review = -1;
  record(
      "Stack", fmt("Undo %s", labels[depth]),
      "Restore the aircraft, waiting lines, gates and clock from one snapshot.",
      "sim = stack[--depth];", fmt("%d saved", depth + 1),
      fmt("%d saved", depth));
}
static void enqueue(Queue *q, int i) {
  Flight *f = &sim.f[i];
  char *old = order(&sim, q);
  int j = q->n++;
  while (j > 0 && sim.f[q->a[j - 1]].priority < f->priority) {
    q->a[j] = q->a[j - 1];
    j--;
  }
  q->a[j] = i;
  record(
      f->priority    ? "Priority queue"
      : q == &sim.in ? "Arrival queue"
                     : "Departure queue",
      fmt("Queue %s", f->id),
      f->priority
          ? "Move past lower priorities only. Equal priorities keep their "
            "arrival order."
          : "Join the rear of the line. The flight at the front stays first.",
      f->priority ? "q->a[j] = i;" : "enqueue(q, i);", old, order(&sim, q));
}
static int add(const char *id, const char *city, int priority, int gate,
               double age) {
  int i = 1;
  while (i < CAP && sim.f[i].id[0])
    i++;
  if (i == CAP || !id[0] || lookup(&sim, id))
    return 0;
  char *old = order(&sim, NULL);
  Flight *f = &sim.f[i];
  *f = (Flight){.next = sim.head,
                .gate = gate,
                .state = gate ? OUT : WAIT,
                .priority = priority,
                .since = sim.t - age};
  snprintf(f->id, sizeof f->id, "%s", id);
  snprintf(f->city, sizeof f->city, "%s", city);
  sim.head = i;
  if (gate)
    sim.gates[gate].flight = i;
  record("Linked list", fmt("Add %s", id),
         "The new flight points to the old first record. The order of these "
         "cards is independent of landing order.",
         "f->next = sim.head; sim.head = i;", old, order(&sim, NULL));
  enqueue(gate ? &sim.out : priority ? &sim.urgent : &sim.in, i);
  return i;
}
static void dispatch(void) {
  int r = sim.turn;
  if (sim.busy[r])
    r = 1 - r;
  if (sim.busy[r])
    return;
  int g = freegate(&sim), land = g && (sim.urgent.n || sim.in.n) &&
                                 (!sim.out.n || sim.urgent.n || !sim.preferOut);
  Queue *q = land ? (sim.urgent.n ? &sim.urgent : &sim.in) : &sim.out;
  if (!q->n)
    return;
  int i = q->a[0];
  Flight *f = &sim.f[i];
  char *old = order(&sim, q);
  const char *kind = f->priority ? "Priority queue"
                     : land      ? "Arrival queue"
                                 : "Departure queue";
  record(kind, fmt("Read %s", f->id),
         "Peek at the first waiting flight. Reading does not change the order.",
         "int i = q->a[0];", old, old);
  q->n--;
  memmove(q->a, q->a + 1, q->n * sizeof(int));
  record(
      kind, fmt("Clear %s", f->id),
      "Remove the request. The plane stays in the linked list until departure.",
      "memmove(q->a, q->a+1, q->n*sizeof(int));", old, order(&sim, q));
  if (land) {
    sim.gates[g].flight = i;
    f->gate = g;
    record("Gate list", fmt("Reserve A%d", g),
           "Walk from A1 to the first empty gate. Only its occupant changes.",
           "sim.gates[g].flight = i;", fmt("A%d free", g),
           fmt("A%d  %s", g, f->id));
  }
  f->state = land ? LAND : TAKE;
  f->p = 0;
  f->runway = r;
  sim.busy[r] = i;
  sim.preferOut = land;
  int was = sim.turn;
  sim.turn = (r + 1) % 2;
  record("Circular queue", fmt("%s on %s", f->id, rw[r]),
         "Check the other runway first next time. Skip a busy runway and wait "
         "if both are occupied.",
         "sim.turn = (r + 1) % 2;", fmt("Check %s", rw[was]),
         fmt("Next check %s", rw[sim.turn]));
}
static void tick(double dt) {
  sim.t += dt;
  for (int i = sim.head, next; i; i = next) {
    Flight *f = &sim.f[i];
    next = f->next;
    if (f->state == PARK && sim.t >= f->ready) {
      f->state = OUT;
      f->since = sim.t;
      enqueue(&sim.out, i);
      continue;
    }
    if (f->state != LAND && f->state != TAKE)
      continue;
    double prev = f->p;
    f->p += dt / (24 + sim.weather * 10);
    if (f->p < 1) {
      if ((int)(prev * 4) != (int)(f->p * 4))
        record("Aircraft route", fmt("%s  %s", f->id, status[f->state]),
               "The flight advances from zero to one. Rain and fog slow each "
               "journey.",
               "f->p += dt / (24 + sim.weather*10);", fmt("%.3f", prev),
               fmt("%.3f", f->p));
      continue;
    }
    sim.busy[f->runway] = 0;
    if (f->state == LAND) {
      f->state = PARK;
      f->priority = 0;
      f->ready = sim.t + 32;
      record("Gate list", fmt("%s parked at A%d", f->id, f->gate),
             "The runway is free. After 32 seconds this flight can join the "
             "departure line.",
             "f->ready = sim.t + 32;", "Landing",
             fmt("A%d  %s", f->gate, f->id));
    } else {
      sim.gates[f->gate].flight = 0;
      record("Gate list", fmt("Free A%d", f->gate),
             "Keep the gate in the list for another plane.",
             "sim.gates[f->gate].flight = 0;", f->id, "Free");
      char *old = order(&sim, NULL);
      int *link = &sim.head;
      while (*link != i)
        link = &sim.f[*link].next;
      *link = next;
      char *title = fmt("%s departed", f->id);
      *f = (Flight){0};
      record("Linked list", title,
             "The previous link now skips the departing aircraft. The "
             "remaining records stay connected.",
             "*link = next;", old, order(&sim, NULL));
    }
  }
  if (guide < 0) {
    if (sim.t >= sim.arrival) {
      if (sim.in.n < 5) {
        char *id;
        do {
          id = fmt("AF%d", 110 + sim.serial++ % 880);
        } while (lookup(&sim, id));
        add(id, sim.serial % 2 ? "Pune" : "Kochi", 0, 0, 0);
      }
      sim.arrival = sim.t + 23;
    }
    dispatch();
  }
}
static void advance(double t) {
  while (t > 0.000001) {
    double d = t > .05 ? .05 : t;
    tick(d);
    t -= d;
  }
}
static void empty(void) {
  sim = (State){.arrival = 14};
  for (int i = 1; i < 6; i++)
    sim.gates[i].next = i + 1;
  total = depth = paused = anim = 0;
  review = guide = -1;
  speed = 1;
}
static void reset(void) {
  empty();
  add("AI202", "Delhi", 0, 0, 0);
  add("6E531", "Mumbai", 0, 5, 0);
  dispatch();
  dispatch();
  sim.f[1].p = .31;
  sim.f[2].p = .58;
  add("AI302", "Mumbai", 0, 0, 162);
  add("6E215", "Delhi", 0, 0, 119);
  add("UK842", "Hyderabad", 0, 0, 84);
  add("SG109", "Chennai", 0, 0, 36);
  add("EK569", "Dubai", 0, 2, 110);
  add("QP142", "Kochi", 0, 6, 63);
  int i = add("AI618", "Pune", 0, 4, 0);
  sim.out.n--;
  sim.f[i].state = PARK;
  sim.f[i].ready = 22;
  total = 0;
  record("Linked list", "Meet AI202",
         "Each plane has a record in the active list. Follow AI202 from the "
         "runway to gate A1.",
         "int i = lookup(&sim, \"AI202\");", order(&sim, NULL),
         order(&sim, NULL));
}
typedef struct {
  State s, stack[30];
  Event events[100];
  char labels[30][42];
  int depth, total, paused, speed;
} Backup;
static Backup backup;
static void startguide(void) {
  backup.s = sim;
  memcpy(backup.stack, stack, sizeof stack);
  memcpy(backup.events, events, sizeof events);
  memcpy(backup.labels, labels, sizeof labels);
  backup.depth = depth;
  backup.total = total;
  backup.paused = paused;
  backup.speed = speed;
  empty();
  guide = 0;
  paused = 1;
  add("AI302", "Mumbai", 0, 0, 20);
  add("6E215", "Delhi", 0, 0, 10);
}
static void exitguide(void) {
  sim = backup.s;
  memcpy(stack, backup.stack, sizeof stack);
  memcpy(events, backup.events, sizeof events);
  memcpy(labels, backup.labels, sizeof labels);
  depth = backup.depth;
  total = backup.total;
  paused = backup.paused;
  speed = backup.speed;
  anim = 0;
  guide = review = -1;
}
static double target;
static void nextguide(void) {
  if (anim) {
    advance(target - sim.t);
    anim = 0;
    return;
  }
  if (++guide == 7) {
    exitguide();
    return;
  }
  if (guide == 1 || guide == 4)
    dispatch();
  if (guide == 5) {
    save("emergency");
    add("EM101", "Chennai", 2, 0, 0);
    dispatch();
  }
  if (guide == 6) {
    undo();
    return;
  }
  target = (double[]){0, 8, 24.2, 56.5, 81, 89}[guide];
  anim = 1;
}
