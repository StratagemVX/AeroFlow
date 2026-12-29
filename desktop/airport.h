#ifndef AEROFLOW_AIRPORT_H
#define AEROFLOW_AIRPORT_H
#include <stdbool.h>

enum { CAP = 24, GATES = 6, LANES = 2, MAX_UNDO = 16, HISTORY = 160 };
typedef enum { LIST, FIFO, HEAP, RING, STACK, TOPICS } Topic;
typedef enum { WAITING, LANDING, PARKED, READY, LEAVING } Phase;
typedef struct {
  char id[9];
  int next, priority, gate, lane;
  unsigned ticket;
  Phase phase;
  float since, progress;
} Flight;
typedef struct {
  int next, occupant;
} Gate;
typedef struct {
  int slot[CAP], front, count;
} Queue;
typedef struct {
  int slot[CAP], count;
} Heap;
typedef struct {
  int slot[LANES], front, rear, count;
} Runways;
typedef struct {
  // Index zero is the null link. Indices survive snapshot copies.
  Flight f[CAP + 1];
  Gate gate[GATES + 1];
  int head, active, busy[LANES], weather, completed;
  unsigned serial;
  Queue in, out;
  Heap emergency;
  Runways free;
  float now;
  bool preferOut;
} Airport;
typedef struct {
  Airport state[MAX_UNDO];
  char label[MAX_UNDO][32];
  int n;
} Stack;
typedef struct {
  Airport a;
  char labels[MAX_UNDO][32];
  int depth;
} View;
typedef struct {
  View before, after;
  Topic topic;
  bool departures;
  int focus;
  char title[64], why[256], code[144], cost[84];
} Event;
typedef struct {
  Airport a;
  Stack undo, redo;
  Event events[HISTORY];
  int start, count;
  bool silent;
} Engine;

extern const char *const skies[], *const lanes[], *const names[];
void init(Engine *e);
void demo(Engine *e);
int request(Engine *e, const char *id, int priority);
bool weather(Engine *e, int w);
bool restore(Engine *e, bool redo);
bool dispatch(Engine *e);
void tick(Engine *e, float dt);
void lesson(Engine *e, Topic topic);
View snapshot(const Engine *e);
const Event *eventAt(const Engine *e, int index);
bool valid(const Airport *a);
#endif
