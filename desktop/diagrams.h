// Included once by main.c. Coordinates are in the fixed 1440 x 900 canvas.
static const char *const rule[] = {
    "Each record links to the next flight by pool index. Zero ends the chain.",
    "The oldest request leaves first. Front advances without shifting the "
    "array.",
    "Compare severity first, then the earlier ticket. The root always wins.",
    "Take from front. Return at rear. Both indices wrap modulo two.",
    "Undo pops the newest checkpoint. Redo brings the saved state back."};
static const char *const intro[] = {
    "The head is the most recently added flight. Follow next to find an older "
    "flight. Gate links stay fixed while their occupants change.",
    "Arrivals and departures use separate queues. Both share the same enqueue "
    "and dequeue functions. The rear marker is the next write slot.",
    "A max-heap is a complete binary tree stored in an array. The parent of "
    "slot k is (k - 1) / 2 for k above zero. Only waiting emergencies enter "
    "it.",
    "Only available runways appear in the queue. A busy runway returns to the "
    "rear after the current route ends. Count separates full from empty.",
    "Each user command saves the airport before changing it. Undo and redo "
    "restore snapshots, including the runway queue and simulation clock."};
static const char *const costText[] = {
    "O(n) search / O(1) relink", "O(1) enqueue and dequeue",
    "O(log n) insert and extract", "O(1) take and return",
    "O(S) per copy of S bytes"};
static const char *const expr[] = {
    "for (i = a->head; i; i = a->f[i].next)\n    visit(i);",
    "rear = (q->front + q->count) % CAP;", "left = 2*k + 1; right = 2*k + 2;",
    "r->rear = (r->rear + 1) % LANES;", "e->a = from->state[--from->n];"};
static const char *summary(const View *v, Topic t, bool out) {
  const Airport *a = &v->a;
  if (t == LIST)
    return fmt("Head %d    /    %d active    /    %u departed", a->head,
               a->active, a->completed);
  if (t == FIFO) {
    const Queue *q = out ? &a->out : &a->in;
    return fmt("Front %d    /    Rear %d    /    %d waiting", q->front,
               (q->front + q->count) % CAP, q->count);
  }
  if (t == HEAP)
    return fmt("Root %s    /    %d emergencies",
               a->emergency.count ? a->f[a->emergency.slot[0]].id : "empty",
               a->emergency.count);
  if (t == RING)
    return fmt("Front %d    /    Rear %d    /    %d free", a->free.front,
               a->free.rear, a->free.count);
  return fmt("Depth %d    /    %s    /    %d active", v->depth,
             skies[a->weather], a->active);
}

static int listOrder(const Airport *a, int *ids) {
  int n = 0;
  for (int i = a->head; i; i = a->f[i].next)
    ids[n++] = i;
  return n;
}
static int orderFor(const Airport *a, int *ids, bool out) {
  if (topic == LIST)
    return listOrder(a, ids);
  if (topic == HEAP) {
    memcpy(ids, a->emergency.slot, sizeof a->emergency.slot);
    return a->emergency.count;
  }
  const Queue *q = out ? &a->out : &a->in;
  for (int j = 0; j < q->count; j++)
    ids[j] = q->slot[(q->front + j) % CAP];
  return q->count;
}
static int findId(const int *ids, int n, int i) {
  for (int k = 0; k < n; k++)
    if (ids[k] == i)
      return k;
  return -1;
}
static Vector2 pos(int j) {
  if (topic == HEAP && offsetPage == 0) {
    int row = j < 1 ? 0 : j < 3 ? 1 : 2, cols = 1 << row;
    return V(69 + (j - cols + 1 + .5f) * 790 / cols, 375 + row * 115);
  }
  return V(162 + 201 * (j % 4), 415 + 139 * (j / 4));
}
static void frameNode(const Airport *a, int i, int j, Vector2 p, bool on,
                      float opacity, bool out) {
  int x = p.x, y = p.y;
  const Flight *f = &a->f[i];
  Color c = on ? MINT : f->priority ? CORAL : SKY;
  stroke(x - 80, y - 38, 160, 76, 11, Fade(c, on ? opacity : .48f * opacity),
         Fade(on ? C(13433F) : LIFT, opacity));
  middle(x, y - 11, -22, Fade(INK, opacity), f->id);
  const Queue *q = out ? &a->out : &a->in;
  const char *detail = topic == LIST ? fmt("[%d]   next %d", i, f->next)
                       : topic == HEAP
                           ? fmt("[%d]  P%d   #%u", j, f->priority, f->ticket)
                           : fmt("slot %d  /  %ds", (q->front + j) % CAP,
                                 (int)(a->now - f->since));
  middle(x, y + 16, 16, Fade(c, opacity), detail);
}
static void nodes(const View *b, const View *v, int focus, bool out, float t) {
  const Airport *a = &v->a;
  int old[CAP], ids[CAP], n = orderFor(a, ids, out),
                          m = orderFor(&b->a, old, out);
  int page = topic == HEAP ? 7 : 8, from = offsetPage * page;
  if (from >= n && from) {
    offsetPage = from = 0;
  }
  int newPage = offsetPage;
  if (n > page) {
    if (button(733, 264, 61, 32, "Prev", from > 0 ? 0 : -1))
      newPage--;
    if (button(798, 264, 61, 32, "Next", from + page < n ? 0 : -1))
      newPage++;
  }
  if (topic == HEAP && from == 0) {
    for (int j = 1; j < n && j < 7; j++) {
      Vector2 p = pos((j - 1) / 2), q = pos(j);
      line(p.x, p.y, q.x, q.y, 2, EDGE);
    }
  } else if (topic != HEAP) {
    for (int j = 0; j < page - 1 && from + j + 1 < n; j++) {
      Vector2 p = pos(j), q = pos(j + 1);
      if (j == 3) {
        line(p.x, p.y + 40, p.x, 482, 2, SKY);
        line(p.x, 482, q.x, 482, 2, SKY);
        arrow(q.x, 482, q.x, q.y - 42, SKY);
      } else
        arrow(p.x + 84, p.y, q.x - 84, q.y, SKY);
    }
  }
  if (n == 0) {
    middle(463, 415, -25, DIM,
           topic == HEAP   ? "No pending emergencies"
           : topic == LIST ? "The chain is empty"
                           : "The queue is empty");
    middle(463, 453, 18, DIM,
           topic == HEAP ? "Add an urgent or critical flight in the simulator."
           : topic == LIST ? "Head is zero."
                           : "Count is zero. Peek and dequeue must wait.");
  }
  for (int j = from; j < from + page && j < m; j++)
    if (findId(ids, n, old[j]) < 0 && t < 1) {
      Vector2 p = pos(j - from);
      p.y -= 65 * t;
      frameNode(&b->a, old[j], j, p, true, 1 - t, out);
    }
  for (int j = from; j < n && j < from + page; j++) {
    int i = ids[j], k = findId(old, m, i);
    Vector2 p = pos(j - from), q = p;
    if (k >= from && k < from + page)
      q = pos(k - from);
    else
      q.y += 55;
    p.x = q.x + (p.x - q.x) * t;
    p.y = q.y + (p.y - q.y) * t;
    // Separate the two moving heap nodes during a parent/child swap.
    if (topic == HEAP && k >= 0 && j != k)
      p.y += (j > k ? 1 : -1) * 48 * sinf(t * PI);
    if (i == focus && j == k)
      p.y -= 10 * sinf(t * PI);
    frameNode(a, i, j, p, i == focus, k < 0 ? t : 1, out);
  }
  offsetPage = newPage;
  if (topic == LIST) {
    if (!from && n)
      middle(162, 352, -16, MINT, "HEAD");
    if (focus && a->f[focus].id[0] && findId(ids, n, focus) < 0) {
      middle(461, 616 + (int)((1 - t) * 20), -20, Fade(MINT, t),
             fmt("New slot [%d]     %s     next = %d", focus, a->f[focus].id,
                 a->f[focus].next));
    }
    text(65, 642, -16, DIM, "GATE LINKS");
    for (int g = 1; g <= GATES; g++) {
      int x = 68 + (g - 1) * 135, i = a->gate[g].occupant;
      if (g < GATES)
        arrow(x + 114, 696, x + 131, 696, DIM);
      box(x, 668, 110, 55, 8,
          i != b->a.gate[g].occupant ? ColorLerp(LIFT, C(18584F), t) : LIFT);
      middle(x + 55, 682, -15, DIM, fmt("A%d", g));
      middle(x + 55, 706, -17, i ? MINT : INK, i ? a->f[i].id : "Free");
    }
  } else if (topic == FIFO) {
    if (!from && n)
      middle(162, 352, -16, MINT, "FRONT");
    const Queue *q = out ? &a->out : &a->in;
    text(65, 635, -16, DIM,
         fmt("%s   /   24 ARRAY SLOTS", out ? "DEPARTURES" : "ARRIVALS"));
    for (int j = 0; j < CAP; j++) {
      int x = 64 + j * 33;
      bool full = (j - q->front + CAP) % CAP < q->count;
      box(x, 668, 30, 34, 5, full ? MINT : LIFT);
      middle(x + 15, 685, -15, full ? DARK : DIM, fmt("%d", j));
      bool f = j == q->front, r = j == (q->front + q->count) % CAP;
      if (f || r)
        middle(x + 15, 720, -15, SKY, f && r ? "F/R" : f ? "F" : "R");
    }
  } else {
    middle(464, 683, -17, DIM,
           from ? "Array view   /   P = priority    # = arrival ticket"
                : "P2  Critical      P1  Urgent      #  Arrival ticket");
    middle(
        464, 714, 17, DIM,
        "A parent outranks its children. Siblings can appear in either order.");
  }
}
static void ring(const View *b, const View *v, float t) {
  const Runways *r = &v->a.free, *old = &b->a.free;
  DrawRing(V(463, 516), 134, 139, 0, 360, 100, EDGE);
  arrow(438, 380, 485, 380, MINT);
  arrow(485, 653, 438, 653, MINT);
  for (int j = 0; j < 2; j++) {
    int x = 327 + j * 272;
    bool used = r->count == 2 || (r->count == 1 && r->front == j);
    stroke(x - 84, 467, 168, 98, 13, used ? MINT : EDGE,
           used ? C(154340) : LIFT);
    middle(x, 490, -16, DIM, fmt("SLOT  %d", j));
    middle(x, 530, -28, used ? MINT : DIM, used ? lanes[r->slot[j]] : "Empty");
  }
  for (int j = 0; j < 2; j++) {
    int x = 163 + 600 * j, i = v->a.busy[j];
    middle(x, 492, -18, DIM, lanes[j]);
    middle(x, 522, -19, i ? AMBER : MINT, i ? v->a.f[i].id : "Idle");
    int p = j ? old->rear : old->front, q = j ? r->rear : r->front;
    float angle = (1 + p + ((q - p + 2) % 2) * t) * PI;
    int xx = 463 + 136 * cosf(angle),
        yy = 516 + 78 * sinf(angle) + (j ? 71 : -71);
    pill(xx - 44, yy - 14, 88, j ? "REAR" : "FRONT", j ? AMBER : SKY);
  }
  middle(463, 515, -19, INK, fmt("%d / 2", r->count));
  middle(463, 711, 18, DIM,
         "Front reads the next free runway. Rear marks the next return slot.");
}
static void stackView(const View *b, const View *v, float t) {
  int n = v->depth, m = b->depth, max = n > m ? n : m;
  int start = max > 5 ? max - 5 : 0;
  line(244, 367, 244, 670, 3, EDGE);
  line(244, 670, 680, 670, 3, EDGE);
  line(680, 670, 680, 367, 3, EDGE);
  if (!n && (m == 0 || t > .92f))
    middle(463, 604, 21, DIM, "Empty stack");
  for (int j = start; j < max; j++) {
    int y = 611 - (j - start) * 57;
    if (j >= m)
      y -= (1 - t) * 45;
    if (j >= n)
      y -= t * 45;
    float alpha = j >= n ? 1 - t : j >= m ? t : 1;
    if (n == m && j == n - 1)
      y -= 9 * sinf(t * PI);
    box(261, y, 400, 48, 8, Fade(j == n - 1 ? MINT : LIFT, alpha));
    middle(460, y + 24, -20, Fade(j == n - 1 ? DARK : INK, alpha),
           fmt("%02d    %s", j + 1, j < n ? v->labels[j] : b->labels[j]));
    if (j == n - 1) {
      arrow(755, y + 24, 695, y + 24, MINT);
      text(764, y + 13, -17, MINT, "TOP");
    }
  }
  middle(463, 710, 18, DIM,
         fmt("Depth %d / 16     |     %s     |     S = %d bytes per airport", n,
             skies[v->a.weather], (int)sizeof(Airport)));
}
