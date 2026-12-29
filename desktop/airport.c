#include "airport.h"
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

const char *const skies[] = {"Clear", "Rain", "Fog"};
const char *const lanes[] = {"09L", "27L"};
const char *const names[] = {"Linked list", "FIFO queue", "Priority queue",
                             "Circular queue", "Undo stack"};

void init(Engine *e) {
  memset(e, 0, sizeof *e);
  for (int i = 1; i < GATES; i++)
    e->a.gate[i].next = i + 1;
  for (int i = 0; i < LANES; i++)
    e->a.free.slot[i] = i;
  e->a.free.count = LANES;
}
View snapshot(const Engine *e) {
  View v = {.a = e->a, .depth = e->undo.n};
  memcpy(v.labels, e->undo.label, sizeof v.labels);
  return v;
}
const Event *eventAt(const Engine *e, int i) {
  return i >= 0 && i < e->count ? &e->events[(e->start + i) % HISTORY] : NULL;
}
static void trace(Engine *e, View before, Topic topic, int focus, bool dep,
                  const char *title, const char *why, const char *code,
                  const char *cost) {
  if (e->silent)
    return;
  if (e->count == HISTORY) {
    e->start = (e->start + 1) % HISTORY;
    e->count--;
  }
  Event *s = &e->events[(e->start + e->count++) % HISTORY];
  s->before = before;
  s->after = snapshot(e);
  s->topic = topic;
  s->focus = focus;
  s->departures = dep;
  snprintf(s->title, sizeof s->title, "%s", title);
  snprintf(s->why, sizeof s->why, "%s", why);
  snprintf(s->code, sizeof s->code, "%s", code);
  snprintf(s->cost, sizeof s->cost, "%s", cost);
}
static void push(Stack *s, const Airport *a, const char *label) {
  if (s->n == MAX_UNDO) {
    memmove(s->state, s->state + 1, (MAX_UNDO - 1) * sizeof(Airport));
    memmove(s->label, s->label + 1, (MAX_UNDO - 1) * sizeof s->label[0]);
    s->n--;
  }
  s->state[s->n] = *a;
  snprintf(s->label[s->n++], 32, "%s", label);
}
static void save(Engine *e, const char *label) {
  View old = snapshot(e);
  push(&e->undo, &e->a, label);
  e->redo.n = 0;
  trace(e, old, STACK, 0, false, "Push a checkpoint",
        "Save the airport before this command. An index still identifies the "
        "same slot in a copy. A new command clears redo.",
        "push(&e->undo, &e->a, label);\ne->redo.n = 0;",
        "O(S) copy. Full stack shifts 15 states.");
}
bool restore(Engine *e, bool redo) {
  Stack *from = redo ? &e->redo : &e->undo, *to = redo ? &e->undo : &e->redo;
  if (!from->n)
    return false;
  View old = snapshot(e);
  push(to, &e->a, from->label[from->n - 1]);
  e->a = from->state[--from->n];
  trace(e, old, STACK, 0, false,
        redo ? "Redo a command" : "Pop the newest checkpoint",
        redo ? "The redo stack returns the state saved by Undo. The current "
               "airport moves back onto the undo stack."
             : "Last in, first out. Save the current state for redo, then "
               "restore the clock, weather, flights and queues together.",
        "push(to, &e->a, label);\ne->a = from->state[--from->n];",
        "O(1) index + O(S) state copy");
  return true;
}
bool weather(Engine *e, int w) {
  if (w < 0 || w > 2 || w == e->a.weather)
    return false;
  save(e, skies[w]);
  View old = snapshot(e);
  e->a.weather = w;
  trace(e, old, STACK, 0, false, "Apply the weather change",
        "The new weather changes route speed. The previous weather remains in "
        "the saved snapshot until Undo pops it.",
        "e->a.weather = w;", "O(1) after saving");
  return true;
}

static void enqueue(Engine *e, Queue *q, int i) {
  View old = snapshot(e);
  bool out = q == &e->a.out;
  assert(q->count < CAP);
  int rear = (q->front + q->count) % CAP;
  q->slot[rear] = i;
  q->count++;
  trace(
      e, old, FIFO, i, out,
      out ? "Join the departure line" : "Join the arrival line",
      "First in, first out. Write into the next free slot after the last "
      "flight. Modulo wraps the index to zero without moving existing entries.",
      "rear = (q->front + q->count) % CAP;\nq->slot[rear] = i;\nq->count++;",
      "O(1) enqueue");
}
static int dequeue(Engine *e, Queue *q) {
  View old = snapshot(e);
  int i = q->slot[q->front];
  bool out = q == &e->a.out;
  trace(e, old, FIFO, i, out, "Peek at the front",
        "Read the oldest request. The flight is still in the line and its "
        "aircraft record remains active.",
        "i = q->slot[q->front];", "O(1) peek");
  q->front = (q->front + 1) % CAP;
  q->count--;
  trace(e, old, FIFO, i, out, "Remove the front request",
        "Advance front and reduce the count. No other records shift. Only the "
        "request leaves the queue, so the aircraft can still move.",
        "q->front = (q->front + 1) % CAP;\nq->count--;", "O(1) dequeue");
  return i;
}
static bool higher(const Airport *a, int i, int j) {
  const Flight *x = &a->f[i], *y = &a->f[j];
  return x->priority != y->priority ? x->priority > y->priority
                                    : x->ticket < y->ticket;
}
static void exchange(Engine *e, int x, int y, bool up) {
  View old = snapshot(e);
  int *s = e->a.emergency.slot;
  int t = s[x];
  s[x] = s[y];
  s[y] = t;
  const Flight *high = &e->a.f[up ? t : s[x]];
  const Flight *low = &e->a.f[up ? s[x] : t];
  char why[240];
  snprintf(why, sizeof why,
           "%s (P%d, ticket %u) outranks %s (P%d, ticket %u). %s Swap slots %d "
           "and %d, then compare again.",
           high->id, high->priority, high->ticket, low->id, low->priority,
           low->ticket,
           high->priority == low->priority
               ? "The earlier ticket breaks the tie."
               : "Higher severity wins.",
           x, y);
  trace(e, old, HEAP, t, false,
        up ? "Sift up one level" : "Sift down one level", why,
        "t = s[x]; s[x] = s[y]; s[y] = t;", "O(1) swap per level");
}
static void insert(Engine *e, int i) {
  Heap *h = &e->a.emergency;
  View old = snapshot(e);
  int k = h->count++;
  h->slot[k] = i;
  trace(e, old, HEAP, i, false, "Append a leaf",
        "A max-heap keeps the strongest request at its root. Fill the next "
        "array slot to keep the tree complete, then check its parent.",
        "k = h->count++;\nh->slot[k] = i;", "O(1) append");
  while (k) {
    int p = (k - 1) / 2;
    if (!higher(&e->a, i, h->slot[p]))
      break;
    exchange(e, k, p, true);
    k = p;
  }
  trace(
      e, snapshot(e), HEAP, i, false, "Check the heap order",
      "Stop at the root or below a stronger parent. Priority 2 is critical, 1 "
      "is urgent. A smaller ticket breaks ties. Siblings need not be sorted.",
      k ? "p = (k - 1) / 2;\nif (!higher(a, i, h->slot[p])) break;"
        : "/* k == 0: the root has no parent. */",
      "O(log n) insertion");
}
static int extract(Engine *e) {
  Heap *h = &e->a.emergency;
  View old = snapshot(e);
  int i = h->slot[0];
  h->slot[0] = h->slot[--h->count];
  trace(e, old, HEAP, i, false, "Extract the maximum",
        "Dispatch the root. If any flights remain, copy the last leaf into the "
        "root and shrink the heap. A stronger child may now need to move up.",
        "i = h->slot[0];\nh->slot[0] = h->slot[--h->count];",
        "O(log n) with repair");
  int k = 0;
  while (2 * k + 1 < h->count) {
    int child = 2 * k + 1;
    if (child + 1 < h->count &&
        higher(&e->a, h->slot[child + 1], h->slot[child]))
      child++;
    if (!higher(&e->a, h->slot[child], h->slot[k]))
      break;
    exchange(e, k, child, false);
    k = child;
  }
  return i;
}
int request(Engine *e, const char *id, int priority) {
  Airport *a = &e->a;
  if (!id || !*id || strlen(id) > 8 || priority < 0 || priority > 2 ||
      a->active == CAP)
    return 0;
  for (const char *p = id; *p; p++)
    if (!isdigit((unsigned char)*p) && !(*p >= 'A' && *p <= 'Z'))
      return 0;
  for (int j = a->head; j; j = a->f[j].next)
    if (strcmp(id, a->f[j].id) == 0)
      return 0;
  char label[32];
  snprintf(label, sizeof label, "Add %s", id);
  save(e, label);
  int i = 1;
  while (a->f[i].id[0])
    i++;
  View old = snapshot(e);
  Flight *f = &a->f[i];
  *f = (Flight){
      .ticket = ++a->serial, .priority = priority, .since = a->now, .lane = -1};
  strcpy(f->id, id);
  trace(e, old, LIST, i, false, "Claim an empty slot",
        "Find a free record in the fixed pool. Its index is the link value. "
        "Zero means no successor. The new record is separate from the chain.",
        "while (a->f[i].id[0]) i++;\nFlight *f = &a->f[i];",
        "O(CAP) search + O(n) duplicate check");
  old = snapshot(e);
  f->next = a->head;
  trace(e, old, LIST, i, false, "Keep the old chain",
        "Set the new record's next link to the current head first. Changing "
        "head too early would lose the remaining flights.",
        "f->next = a->head;", "O(1) link");
  old = snapshot(e);
  a->head = i;
  a->active++;
  trace(e, old, LIST, i, false, "Publish the new head",
        "Start traversal at this flight. Following next reaches every older "
        "record once. Landing order is stored separately in the queue.",
        "a->head = i;\na->active++;", "O(1) head insertion");
  if (priority)
    insert(e, i);
  else
    enqueue(e, &a->in, i);
  return i;
}

static void assign(Engine *e, int i) {
  Airport *a = &e->a;
  Runways *r = &a->free;
  View old = snapshot(e);
  int lane = r->slot[r->front];
  r->front = (r->front + 1) % LANES;
  r->count--;
  a->busy[lane] = i;
  a->f[i].lane = lane;
  trace(e, old, RING, i, false,
        r->front ? "Take the first free runway" : "Wrap front to zero",
        "Only idle runways are in this ring. Read front and remove that runway "
        "until its route finishes. The count distinguishes empty from full "
        "when front equals rear.",
        "lane = r->slot[r->front];\nr->front = (r->front + 1) % "
        "LANES;\nr->count--;",
        "O(1) runway assignment");
}
static void release(Engine *e, int i) {
  Airport *a = &e->a;
  Runways *r = &a->free;
  int lane = a->f[i].lane;
  View old = snapshot(e);
  a->busy[lane] = 0;
  a->f[i].lane = -1;
  r->slot[r->rear] = lane;
  r->rear = (r->rear + 1) % LANES;
  r->count++;
  trace(
      e, old, RING, i, false,
      r->rear ? "Return a free runway" : "Wrap rear to zero",
      "Return the runway at rear, then advance rear modulo two. An older "
      "available runway always stays ahead of the one just returned.",
      "r->slot[r->rear] = lane;\nr->rear = (r->rear + 1) % LANES;\nr->count++;",
      "O(1) return");
}
bool dispatch(Engine *e) {
  Airport *a = &e->a;
  if (!a->free.count)
    return false;
  int g = 1;
  while (g && a->gate[g].occupant)
    g = a->gate[g].next;
  bool land = g && (a->emergency.count ||
                    (a->in.count && (!a->preferOut || !a->out.count)));
  if (!land && !a->out.count)
    return false;
  int i = land ? (a->emergency.count ? extract(e) : dequeue(e, &a->in))
               : dequeue(e, &a->out);
  Flight *f = &a->f[i];
  if (land) {
    View old = snapshot(e);
    a->gate[g].occupant = i;
    f->gate = g;
    trace(e, old, LIST, i, false, "Reserve a gate",
          "Walk the gate links from A1 until an empty gate appears. Reserve it "
          "before landing. A full terminal blocks arrivals but still allows "
          "departures.",
          "while (g && a->gate[g].occupant)\n    g = "
          "a->gate[g].next;\na->gate[g].occupant = i;",
          "O(g) gate search");
  }
  f->phase = land ? LANDING : LEAVING;
  f->progress = 0;
  a->preferOut = land;
  assign(e, i);
  return true;
}
static void unlinkFlight(Engine *e, int i) {
  Airport *a = &e->a;
  Flight *f = &a->f[i];
  int *link = &a->head;
  while (*link != i) {
    trace(e, snapshot(e), LIST, *link, false, "Follow the next link",
          "This record is not the departing aircraft. Advance to its next "
          "field. A pointer to the incoming link also lets us remove the head.",
          "link = &a->f[*link].next;", "O(n) worst-case traversal");
    link = &a->f[*link].next;
  }
  View old = snapshot(e);
  *link = f->next;
  a->gate[f->gate].occupant = 0;
  *f = (Flight){0};
  a->active--;
  a->completed++;
  trace(
      e, old, LIST, i, false, "Bypass the departing node",
      "Point the incoming link at the departing flight's successor. Clear its "
      "gate and recycle the pool slot. No neighboring record has to move.",
      "*link = f->next;\na->gate[f->gate].occupant = 0;\n*f = (Flight){0};",
      "O(1) after finding the link");
}
static void advance(Engine *e, float dt) {
  Airport *a = &e->a;
  a->now += dt;
  for (int i = a->head, next; i; i = next) {
    Flight *f = &a->f[i];
    next = f->next;
    if (f->phase == PARKED && a->now - f->since >= 12) {
      f->phase = READY;
      f->since = a->now;
      enqueue(e, &a->out, i);
    } else if (f->phase == LANDING || f->phase == LEAVING) {
      f->progress += dt / (14 + 5 * a->weather);
      if (f->progress < 1)
        continue;
      f->progress = 1;
      release(e, i);
      if (f->phase == LEAVING)
        unlinkFlight(e, i);
      else {
        f->phase = PARKED;
        f->since = a->now;
        f->priority = 0;
      }
    }
  }
}
void tick(Engine *e, float dt) {
  while (dt > 0) {
    float d = dt > .05f ? .05f : dt;
    advance(e, d);
    while (dispatch(e)) {
    }
    dt -= d;
  }
}
void demo(Engine *e) {
  init(e);
  e->silent = true;
  request(e, "AI302", 0);
  request(e, "6E215", 0);
  tick(e, 15);
  request(e, "QP142", 0);
  tick(e, 6);
  request(e, "UK842", 0);
  tick(e, 2);
  request(e, "SG109", 0);
  request(e, "AI618", 0);
  request(e, "EK569", 0);
  e->undo.n = 0;
  e->silent = false;
  trace(e, snapshot(e), FIFO, e->a.in.slot[e->a.in.front], false,
        "Three aircraft are waiting",
        "Both runways are in use. Read the first arrival without removing it. "
        "A new landing needs an idle runway and an empty gate.",
        "i = q->slot[q->front];", "O(1) peek");
}

// Guided scenarios run the same operations as the live airport. Filter the
// recorded events only after executing the scenario, preserving real frames.
void lesson(Engine *e, Topic topic) {
  init(e);
  if (topic == STACK) {
    request(e, "AI302", 0);
    weather(e, 1);
    weather(e, 2);
    restore(e, false);
    restore(e, false);
    restore(e, true);
    restore(e, false);
    restore(e, false);
    if (!restore(e, false))
      trace(
          e, snapshot(e), STACK, 0, false, "Guard against underflow",
          "There is nothing left to pop. Check depth before reading any array "
          "slot. An extra Undo leaves the airport unchanged.",
          "if (!from->n) return false;", "O(1) empty check");
  } else if (topic == HEAP) {
    request(e, "EM101", 1);
    request(e, "EM202", 2);
    request(e, "EM303", 2);
    request(e, "EM404", 1);
    request(e, "EM505", 1);
    dispatch(e);
    dispatch(e);
  } else {
    request(e, "AI302", 0);
    request(e, "6E215", 0);
    request(e, "UK842", 0);
    dispatch(e);
    dispatch(e);
    if (topic == RING && !dispatch(e))
      trace(e, snapshot(e), RING, 0, false, "Both runways are busy",
            "The free count is zero. UK842 keeps its place. No emergency or "
            "routine arrival can interrupt a movement already in progress.",
            "if (!a->free.count) return false;", "O(1) empty check");
    advance(e, 15);
    if (topic == RING)
      dispatch(e);
    else {
      advance(e, 13);
      dispatch(e);
      advance(e, 15);
    }
  }
  int k = 0;
  for (int j = 0; j < e->count; j++)
    if (e->events[j].topic == topic) {
      if (k != j)
        e->events[k] = e->events[j];
      k++;
    }
  e->count = k;
}
bool valid(const Airport *a) {
  int seen[CAP + 1] = {0}, queued[CAP + 1] = {0}, run[LANES] = {0}, n = 0;
  for (int i = a->head; i; i = a->f[i].next) {
    if (i < 1 || i > CAP || seen[i]++ || !a->f[i].id[0])
      return false;
    n++;
  }
  if (n != a->active)
    return false;
  for (int j = 0; j < 2; j++) {
    const Queue *q = j ? &a->out : &a->in;
    if (q->count < 0 || q->count > CAP)
      return false;
    for (int k = 0; k < q->count; k++) {
      int i = q->slot[(q->front + k) % CAP];
      if (i < 1 || i > CAP || !seen[i] || queued[i]++ ||
          a->f[i].phase != (j ? READY : WAITING) || a->f[i].priority)
        return false;
    }
  }
  if (a->emergency.count < 0 || a->emergency.count > CAP)
    return false;
  for (int k = 0; k < a->emergency.count; k++) {
    int i = a->emergency.slot[k];
    if (i < 1 || i > CAP || !seen[i] || queued[i]++ || !a->f[i].priority ||
        a->f[i].phase != WAITING)
      return false;
    if (k && higher(a, i, a->emergency.slot[(k - 1) / 2]))
      return false;
  }
  const Runways *r = &a->free;
  if (r->count < 0 || r->count > LANES ||
      (r->front + r->count) % LANES != r->rear)
    return false;
  for (int k = 0; k < r->count; k++) {
    int lane = r->slot[(r->front + k) % LANES];
    if (lane < 0 || lane >= LANES || run[lane]++ || a->busy[lane])
      return false;
  }
  for (int k = 0; k < LANES; k++)
    if (!run[k]) {
      int i = a->busy[k];
      if (i < 1 || i > CAP || !seen[i] || a->f[i].lane != k)
        return false;
    }
  for (int g = 1; g <= GATES; g++) {
    int i = a->gate[g].occupant;
    if (i && (i < 1 || i > CAP || !seen[i] || a->f[i].gate != g))
      return false;
  }
  for (int i = 1; i <= CAP; i++) {
    const Flight *f = &a->f[i];
    if (!!f->id[0] != !!seen[i])
      return false;
    if (!seen[i])
      continue;
    if (!!queued[i] != (f->phase == WAITING || f->phase == READY))
      return false;
    if (f->phase != WAITING &&
        (f->gate < 1 || f->gate > GATES || a->gate[f->gate].occupant != i))
      return false;
    if (f->phase == LANDING || f->phase == LEAVING) {
      if (f->lane < 0 || f->lane >= LANES || a->busy[f->lane] != i)
        return false;
    } else if (f->lane != -1)
      return false;
  }
  return true;
}
