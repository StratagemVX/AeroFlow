typedef struct {
  const char *name, *goal, *rule, *why, *cost, *question, *yes, *no, *alt;
} Lesson;
static Lesson lessons[] = {
    {"Queue", "Who lands first?", "First in, first out (FIFO)",
     "Arrivals join the rear. Each routine flight keeps its position until a "
     "runway and a gate are available.",
     "Append O(1), shift O(n).", "A fourth plane arrives. Who goes first?",
     "AI302", "SG109",
     "A stack would pick the newest flight, SG109. Older flights could wait "
     "forever."},
    {"Priority queue", "Who needs the runway most?", "Highest urgency first",
     "An emergency can move ahead of routine arrivals. Equal scores retain "
     "their order. A landing already underway continues.",
     "Ordered insertion O(n).", "Who goes first, urgent or critical?",
     "Critical", "Urgent",
     "A plain queue would leave a critical aircraft behind an earlier routine "
     "flight."},
    {"Linked list", "How do we remove a flight?", "Follow the next link",
     "Each flight stores the index of its successor. The first index lives in "
     "head. Zero marks the end. Gates have their own links.",
     "Search O(n), relink O(1).", "After removing 6E215, who follows AI302?",
     "UK842", "6E215",
     "A packed array may have to move many records to close one gap."},
    {"Stack", "Which command should Undo reverse?", "Last in, first out (LIFO)",
     "Each command first saves a copy of the airport. Undo restores the newest "
     "copy including the time, gates and queues.",
     "Pop O(1), plus the cost of copying state.",
     "Add a plane, then rain. Undo which?", "Rain", "Aircraft",
     "Restoring the oldest copy would remove both the plane and the rain."},
    {"Circular queue", "Which runway gets the next turn?",
     "Move forward, then wrap around",
     "A rotating index chooses the first runway to check. A busy runway is "
     "skipped. Both busy means no clearance.",
     "Two runway checks take O(1).", "After runway index 1, what comes next?",
     "Index 0", "Index 1",
     "Always checking 09L first can leave 27L idle when both are free."}};
typedef struct {
  char code[96], old[160], now[160], why[180];
} Step;
static Step lab[50];
static int steps, topic, frame, choice, playing, live, detail, labpriority = 2;
static char ids[3][10] = {"AI302", "6E215", "UK842"};
static double studytime;
static int starts[] = {2, 35, 9, 43, 18};
static void row(const char *code, const char *before, const char *after,
                const char *why) {
  Step *r = &lab[steps++];
  snprintf(r->code, 96, "%s", code);
  snprintf(r->old, 160, "%s", before);
  snprintf(r->now, 160, "%s", after);
  snprintf(r->why, 180, "%s", why);
}
static void buildlab(void) {
  steps = 0;
  const char *a = ids[0], *b = ids[1], *d = ids[2];
  char ab[80], abc[100], bc[80];
  snprintf(ab, 80, "%s > %s", a, b);
  snprintf(abc, 100, "%s > %s", ab, d);
  snprintf(bc, 80, "%s > %s", b, d);
  row("const char *flight = first;", "Empty", a, "The flight name is text.");
  row("size_t size = strlen(flight);", a,
      fmt("%zu letters and digits", strlen(a)),
      "Count the characters in the flight ID.");
  row("q[n++] = first;", "Empty", a, "Add the first request.");
  row("q[n++] = second;", a, ab, "Join behind the first flight.");
  row("q[n++] = third;", ab, abc, "Append to the rear.");
  row("const char *front = q[0];", abc, abc,
      "Read the first ID without removing it.");
  row("memmove(q, q+1, --n * sizeof *q);", abc, bc,
      "Clear the front flight. Move the others forward.");
  row("memmove(q, q+1, --n * sizeof *q);", bc, d,
      "The second aircraft is next.");
  row("if (n) --n;", d, "Empty", "The last request leaves.");
  row("head = third;", "Empty", d, "Start with the last aircraft.");
  row("second->next = head; head = second;", d, bc,
      "Connect to the previous first record.");
  row("first->next = head; head = first;", bc, abc, "Add a new head.");
  row("first->next = second->next;", abc, fmt("%s > %s", a, d),
      "Skip the middle record.");
  row("head = head->next;", fmt("%s > %s", a, d), d,
      "The second remaining node becomes the head.");
  row("node = node->next;", d, "End", "Stop at the end of the chain.");
  row("gate = freegate(&sim);", "A1 busy > A2 free", "A2",
      "Skip occupied gates.");
  row("sim.gates[2].flight = i;", "A2 free", fmt("A2 %s", a), "Reserve A2.");
  row("sim.gates[2].flight = 0;", fmt("A2 %s", a), "A2 free",
      "Free the gate, keep the node.");
  for (int i = 0; i < 4; i++)
    row(fmt("turn = (%d + 1) %% 2;", i % 2), rw[i % 2], rw[1 - i % 2],
        "The remainder wraps index 1 back to 0.");
  row("if (busy[r]) r = 1 - r;", "09L busy", "Check 27L",
      "Skip a busy runway.");
  row("if (busy[r]) return;", "Both busy", "Both busy",
      "Wait without removing a request.");
  row("busy[1] = 0;", "27L busy", "27L free", "Release the slot.");
  row("busy[1] = i;", "27L free", fmt("27L %s", a),
      "The next flight can use it.");
  for (int i = 0; i < 4; i++)
    row("p += 6.0 / 24.0;", fmt("%d%%", 25 * i), fmt("%d%%", 25 * (i + 1)),
        "Six seconds completes a quarter of a clear-weather trip.");
  row("ready = now + 32;", "24 seconds", "56 seconds",
      "Wait for the turnaround.");
  row("out[n++] = first;", "Empty", a, "Join the departure queue.");
  row("busy[0] = out[0];", "09L free", fmt("09L %s", a), "Begin takeoff.");
  row("busy[0] = 0;", fmt("09L %s", a), "09L free", "The plane has departed.");
  row("gate->flight = 0;", a, "Free", "Reuse the gate.");
  const char *rank = labpriority == 2 ? "EM202 > EM101" : "EM101 > EM202";
  row("enqueue(&sim.in, i);", "Empty", a, "The routine arrival waits.");
  row("enqueue(&sim.urgent, i);", a, fmt("EM101 > %s", a),
      "Urgent goes before routine.");
  row("enqueue(&sim.urgent, j);", "EM101", rank,
      labpriority == 2 ? "Critical outranks urgent."
                       : "Equal scores preserve arrival order.");
  row("int i = sim.urgent.a[0];", rank, rank, "Read the highest priority.");
  row("dispatch();", rank, labpriority == 2 ? "EM101" : "EM202",
      "Clear one emergency when a runway and gate are free.");
  row("State *alias = &sim;", "Clear", "Clear",
      "An alias refers to the same airport.");
  row("alias->weather = 1;", "Clear", "Rain", "The original changes too.");
  row("State copy = sim;", "Rain", "Rain", "Store a separate copy.");
  row("save(\"aircraft\");", "Empty", "Before aircraft",
      "Save before adding the flight.");
  row("save(\"rain\");", "Before aircraft", "Before rain > Before aircraft",
      "The last save sits on top.");
  row("undo();", "Rain + aircraft", "Clear + aircraft", "Undo rain first.");
  row("undo();", "Clear + aircraft", "Clear",
      "Undo the earlier aircraft command.");
  row("int wait1 = 30 - 20;", "Arrived at 20", "10 s",
      "Current time minus arrival time.");
  row("int wait2 = 30 - 10;", "Arrived at 10", "20 s",
      "Calculate the second wait.");
  row("double avg = (wait1 + wait2) / 2.0;", "10 s + 20 s", "15 s",
      "Divide by two flights.");
}
