# AeroFlow · Airport traffic control simulator

Follow an aircraft from approach to departure and see the JavaScript operations that move it through the airport. The simulator pairs an interactive 3D airfield with a live view of queues, linked lists, runway assignments and undo history.

![Daytime airport with live data structures and waiting times](docs/screenshots/simulator.png)

## Start here

Download and extract the project. Open **index.html** in a modern browser. The simulator runs locally without an account, API key or build step. For a local server, run this command from the project folder and visit [localhost:8000](http://127.0.0.1:8000/).

```sh
python -m http.server 8000 --bind 127.0.0.1
```

1. Select **Flight guide**. Follow AI302 through the seven stages. Predict which aircraft will move next before advancing.
2. Return to **Live simulation**. Pause, add an aircraft, then request an emergency landing. Watch how the order changes. Undo the command to restore the saved airport.
3. Select an entry in **Operation history** to inspect the values at that instant. Return to live mode to continue. Reviewing history and undoing a command are separate actions.
4. Open **DSA Visualizer** to practice one data structure at a time. Compare the example to the simulator's live state. **Activity log** lists airport events.
5. Open [the code lab](lab/AeroFlow-Code-Lab.html) locally for 50 steps with editable inputs. To see the worked examples in a terminal, run `node lab/AeroFlow-Examples.js` with Node.js 18 or newer.

![AI302 landing during the flight guide](docs/screenshots/guide.png)

## What changes when AI302 lands?

A data structure is a way to organize values. Here a flight number can appear in several places because each place answers a different question. The queue says who is waiting. The active list says who is still at the airport.

| Operation in the guide | Before | After |
| --- | --- | --- |
| Read the front with `q[0]` | AI302, 6E215 | Same order. The result is AI302 |
| Remove the request with `q.shift()` | AI302, 6E215 | 6E215. AI302 still has an active record |
| Reserve the first free gate | A1 holds `null` | A1 holds AI302 |
| Assign runway index 0 | Both free | 09L holds AI302 |
| Advance the pointer | 0 | (0 + 1) % 2 = 1, so check 27L next |
| Finish landing | AI302 is landing | 09L is free. AI302 is parked at A1 |
| Finish turnaround | AI302 is parked | AI302 joins the departure queue |
| Complete departure | AI302 is active | Release the gate and runway, then unlink AI302 |

The scheduler checks for an available runway **before** removing a request. A landing also requires a free gate. If both runways are occupied, an emergency waits for a slot. It cannot interrupt a flight already moving. When both ordinary queues are eligible, the scheduler alternates between arrivals and departures.

## Five data structures and why they fit

| Structure | Decision it supports | Implementation and cost |
| --- | --- | --- |
| Queue | Which regular request arrived first? | Separate arrival and departure arrays. Append with `push` in amortized O(1). Removing the front with `shift` can cost O(q) for q requests. |
| Priority queue | Which emergency should go first? | Sort the emergency IDs by decreasing priority. Equal priorities retain arrival order. Each comparison performs two O(n) active-list lookups. |
| Linked list | Which flights are active and which gate is free? | A node stores a record and a link to the next node. Inserting at the head takes O(1) pointer changes. Searching n aircraft or g gates takes O(n) or O(g). |
| Stack | Which command should undo restore? | Save up to 30 snapshots. Pop the newest first. Copying a snapshot takes time and memory proportional to the saved state. |
| Circular queue | Which runway should we check next? | A rotating index over two slots implements round-robin selection. Checking both is O(1). Busy slots are skipped. |

These costs describe individual operations. Capturing the visual trace adds work. For example, the display copies state so you can review up to 100 operations without rerunning the simulation.

![Priority queue with an emergency and before and after values](docs/screenshots/priority.png)

<details>
<summary>View the other four guided exercises</summary>

### First in, first out

![Queue exercise](docs/screenshots/queue.png)

### Aircraft and gate links

![Linked list exercise](docs/screenshots/linked-list.png)

### Last in, first out

![Stack exercise](docs/screenshots/stack.png)

### Runway rotation

![Circular queue exercise](docs/screenshots/circular.png)

</details>

## Explore the airport

Drag the view, zoom, follow an aircraft or switch to the map. Compare the runway lights at night with the daytime view. Change weather to see each route take 24 simulated seconds in clear conditions, 34 in rain or 44 in fog. Playback speed changes how fast simulated time passes.

| Night lighting | Rain |
| --- | --- |
| ![Night flight](docs/screenshots/night.png) | ![Rain over the airport](docs/screenshots/rain.png) |
| **Overhead map** | **Activity log** |
| ![Map](docs/screenshots/map.png) | ![Log](docs/screenshots/events.png) |

### Live state and standalone practice

| Live structures | Code lab |
| --- | --- |
| ![Live data](docs/screenshots/live.png) | ![Editable priority example](docs/screenshots/code-lab.png) |

<details>
<summary>Mobile screenshots at 390 CSS pixels wide</summary>

<img src="docs/screenshots/mobile.png" width="320" alt="Mobile simulator"> <img src="docs/screenshots/mobile-practice.png" width="320" alt="Mobile practice">

</details>

## Read the source

Start with [schedule()](trace.js). Follow the selected flight into [tick()](app.js) to see how elapsed time changes its position and state.

| File | Responsibility |
| --- | --- |
| [index.html](index.html) | Page layout, controls and script loading |
| [app.js](app.js) | Simulation clock, state, flight forms, map, metrics and undo |
| [airfield.js](airfield.js) | Browser canvas renderer, 3D projection, aircraft, scenery and camera |
| [trace.js](trace.js) and [trace.css](trace.css) | Dispatch, gate allocation, operation history and value comparisons |
| [tour.js](tour.js) | Repeatable flight guide using the simulator scheduler |
| [learn.js](learn.js) and [learn.css](learn.css) | Step-by-step practice and prediction exercises |
| [lab](lab/) | Self-contained browser lesson and command-line examples |
| [film](film/) | Optional nine-minute video production scripts and input specifications |

The simulation runs in memory. Reloading resets the session. This is a teaching model with simplified motion, weather and scheduling. It is unsuitable for controlling real aircraft.

## Verify and regenerate screenshots

Use Python 3 and Chromium through Playwright. The test **rewrites** the 15 images in [docs/screenshots](docs/screenshots/).

```sh
python -m pip install playwright
python -m playwright install chromium
python tests/browser.py
```

Set `CHROMIUM_PATH` to use an existing Chromium executable. [The test](tests/browser.py) checks gate reservation and release, departure, emergency ordering with ties, undo, history limits, horizontal overflow and the lab's final waiting-time calculation. Desktop and mobile captures use browser viewports, not physical phone hardware.
