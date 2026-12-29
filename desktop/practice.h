// A viva question and a worked reason for each practice airport.
typedef struct {
  const char *question, *choice[2], *reason;
  int answer;
} Question;
static const Question questions[TOPICS] = {
    {"UK842 links to 6E215, which links to AI302. If 6E215 departs, where "
     "should UK842 point?",
     {"Zero", "AI302"},
     "Copy 6E215's successor into UK842's next field before releasing the "
     "slot. Zero would cut AI302 out of the list.",
     1},
    {"AI302, 6E215 and UK842 arrive in that order. AI302 leaves the line. Who "
     "is at the front now?",
     {"6E215", "UK842"},
     "Increment front by one. 6E215 is the oldest remaining request. No "
     "element has to be copied.",
     0},
    {"EM202 and EM303 are both critical. EM202 has ticket 2 and EM303 has "
     "ticket 3. Which one is dispatched first?",
     {"EM303", "EM202"},
     "Severity ties are resolved by the smaller ticket. This preserves arrival "
     "order even though heap swaps change array positions.",
     1},
    {"Front and rear are both zero. The count is two in a two-slot runway "
     "ring. Is the queue full or empty?",
     {"Full", "Empty"},
     "Both indices wrap to zero. The count equals capacity, so both runways "
     "are available. With a zero count both would be busy.",
     0},
    {"Start in clear weather. Select rain, then fog. What does one Undo "
     "restore?",
     {"Clear", "Rain"},
     "The newest checkpoint was taken immediately before fog. It contains "
     "rain. Another Undo would restore clear weather.",
     1}};
static int choice = -1;
static bool quiz;
static void practice(void) {
  const Question *q = &questions[topic];
  box(0, 0, W, H, 0, Fade(BLACK, .72f));
  panel(368, 213, 704, 474);
  text(408, 249, -18, MINT,
       fmt("PREDICT THE RESULT     /     %s", names[topic]));
  paragraph(408, 301, 625, 24, INK, q->question);
  for (int i = 0; i < 2; i++) {
    if (button(408 + i * 319, 420, 304, 52, q->choice[i],
               choice < 0       ? 0
               : q->answer == i ? 2
                                : 3))
      choice = i;
  }
  if (choice >= 0) {
    text(408, 503, -20, choice == q->answer ? MINT : AMBER,
         choice == q->answer ? "Correct"
                             : fmt("Answer     %s", q->choice[q->answer]));
    paragraph(408, 539, 617, 19, DIM, q->reason);
  }
  if (button(796, 616, 236, 45, "Back to the lesson", 1) ||
      IsKeyPressed(KEY_ESCAPE))
    quiz = false;
}
