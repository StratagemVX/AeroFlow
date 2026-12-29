# AeroFlow • Airport traffic control in C

AeroFlow is a desktop simulator for learning data structures. Follow an aircraft from arrival to takeoff, freeze the airport to inspect its records, or replay one operation at a time. The C11 program opens a native Raylib window and runs offline after setup.

[Run in VS Code](#run-in-vs-code-on-windows) · [Try the three modes](#three-modes) · [Classroom demo](#two-minute-classroom-demonstration) · [C implementation](#what-the-c-code-implements)

![F1 Airport simulator with two active runways, six gates, waiting aircraft and the control tower](docs/screenshots/desktop/airport.png)

## Run in VS Code on Windows

These steps target Windows x64. Allow internet access for the initial downloads. The desktop build uses GCC, Raylib 5.5 and an OpenGL 3.3 graphics driver. You can keep your browser closed throughout.

### 1. Check the development tools

In PowerShell, check which tools are available.

```powershell
git --version
code --version
gcc -dumpmachine
```

If the first two commands work and GCC reports `x86_64-w64-mingw32`, skip to step 2.

<details>
<summary>Install missing tools from the terminal</summary>

Run only the commands for tools you need. The last command installs MSYS2, which provides the GCC toolchain.

```powershell
winget install --exact --id Git.Git
winget install --exact --id Microsoft.VisualStudioCode
winget install --exact --id MSYS2.MSYS2
```

For GCC, open **MSYS2 UCRT64** from the Start menu. Update the packages with `pacman -Syu`. If it asks you to close the shell, reopen UCRT64 and repeat the update. Then run

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc
```

Add `C:\msys64\ucrt64\bin` to your Windows **user Path**. Adjust the folder if you chose a different install location. Put it above older MinGW entries. Close every VS Code window, open a new PowerShell window and repeat the checks. Use `where.exe gcc` to see which compiler comes first.

</details>

### 2. Open the whole project

For a fresh copy, run these commands in PowerShell from your projects folder.

```powershell
git clone https://github.com/StratagemVX/AeroFlow.git
cd AeroFlow
code .
```

If you already have a clean clone on `main`, run `git pull --ff-only` inside it and then `code .`. You can also use **File → Open Folder**. The Explorer should show `.vscode`, `desktop` and `public` together.

### 3. Set up Raylib once

In VS Code, select **Terminal → New Terminal** and choose **PowerShell**. The commands below download the official MinGW-w64 SDK directly, check the archive and put it in the local `raylib` folder. Skip this step if you already have the matching header and static library.

```powershell
$archive = Join-Path $env:TEMP 'raylib-5.5_win64_mingw-w64.zip'
$url = 'https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_win64_mingw-w64.zip'
Invoke-WebRequest -Uri $url -OutFile $archive -UseBasicParsing -ErrorAction Stop
$expected = 'fe8feda1b92fc02826e2d19c631d648fd0563b93b144893fe18140e9fe4fb6fd'
if ((Get-FileHash -Algorithm SHA256 $archive).Hash -ne $expected) { throw 'SDK checksum mismatch' }
if (Test-Path .\raylib) { throw 'Check your existing raylib folder before installing' }
$stage = Join-Path $env:TEMP ([guid]::NewGuid().ToString())
Expand-Archive -LiteralPath $archive -DestinationPath $stage -ErrorAction Stop
Move-Item -LiteralPath (Join-Path $stage 'raylib-5.5_win64_mingw-w64') -Destination .\raylib -ErrorAction Stop
Test-Path .\raylib\include\raylib.h
Test-Path .\raylib\lib\libraylib.a
```

Both checks should print `True`. Git ignores the local SDK folder.

### 4. Build and launch

1. Close any running copy of AeroFlow.
2. Press **Ctrl+Shift+B**. If prompted, select **AeroFlow - Build and run Raylib desktop**. You can also select that task under **Terminal → Run Task**.
3. Wait for the **Airport simulator** window. You should see two active runways, the terminal and a control tower. Maximize the window and press **Space** to pause.
4. Click the application window before using **F1**, **F2** or **F3**. These shortcuts also have meanings inside VS Code.
5. After the first build, run `.\AeroFlow.exe` from the project folder whenever you want to demonstrate the simulator offline. Keep the `public` folder with its two fonts beside the executable.

The [default VS Code task](.vscode/tasks.json) builds [desktop/main.c](desktop/main.c) and [desktop/airport.c](desktop/airport.c) together. You do not need Live Server, a web page, Node.js or a database.

<details>
<summary>Manual PowerShell build and troubleshooting</summary>

Run this equivalent build from the repository root.

```powershell
gcc -std=c11 -O2 -Wall -Wextra -Iraylib/include desktop/main.c desktop/airport.c -o AeroFlow.exe -Lraylib/lib -static -mwindows -lraylib -lopengl32 -lgdi32 -lwinmm -lm
if ($LASTEXITCODE -eq 0) { .\AeroFlow.exe }
```

| Symptom | What to check |
| --- | --- |
| The browser opens, or an older dashboard appears | Close it and use the Raylib task in step 4. The root `main.c` and `public/index.html` belong to the earlier edition. |
| The build task is missing | Open the folder that contains `.vscode/tasks.json`. Opening an individual C file will not load the project task. |
| GCC is missing or targets 32-bit Windows | Check `where.exe gcc` and `gcc -dumpmachine`, then restart VS Code after fixing Path. |
| Missing `raylib.h` or `cannot find -lraylib` | Repeat the two file checks in step 3. Watch for an extra SDK folder inside `raylib`. |
| Undefined references | Use the supplied task. Single-file **Run Code** skips the second C file or the linker flags. |
| Permission denied while linking | Close the running executable before rebuilding. |
| The window closes immediately | Remove `-mwindows` from the manual command and run it in the terminal to see startup diagnostics. Check the graphics driver. |

</details>

### Linux

With GCC and the Raylib desktop development library installed, run `make run`. For an unpacked static SDK use `make run RAYLIB=/path/to/unpacked-raylib`.

## Three modes

### F1 · Airport simulator

The opening screenshot shows the live airport. Press **Space** to pause. Choose **Add aircraft** or **Emergency landing**, enter a unique flight ID and choose the priority. Use **+ 5 sec** to advance the clock in controlled increments. Rain and fog slow movement.

### F2 · DSA visualizer

![F2 DSA visualizer showing five emergency requests in a binary max-heap with EM202 at the root](docs/screenshots/desktop/visualizer.png)

Inspect the actual airport while its clock is paused. In this example, EM202 and EM303 are both critical. Ticket 8 wins over ticket 10, so EM202 is at the root. Use **Previous** to inspect an earlier operation, then **Current state** to return.

### F3 · Step-by-step learning

![F3 circular queue lesson showing the rear index wrapping to zero, with C code and before and after values](docs/screenshots/desktop/learning.png)

Work through 56 steps in a separate practice airport. In **Circular queue**, step 5 of 6, the rear index wraps from 1 to 0. Front and rear now match, but the count is 2, so both runways are free. Choose **Test yourself** to check your explanation.

| Topic key | Structure | Guided steps |
| --- | --- | ---: |
| 1 | Linked list | 13 |
| 2 | FIFO queue | 11 |
| 3 | Priority queue | 15 |
| 4 | Circular queue | 6 |
| 5 | Undo stack | 11 |

In F2 and F3, use **Left** and **Right** to change steps, **Home** to restart, and **Space** to play or pause. Click the timeline to jump to a step. **Esc** closes a dialog or returns to the airport.

### Two-minute classroom demonstration

1. Press **F1**, then **Reset** to start paused with both runways occupied. Add EM101 as **Urgent**, then EM202 as **Critical** and EM303 as **Critical**.
2. Press **F2**, then **3**. Use **Restart** and **Next** to show EM202 rising above EM101. Explain why EM303 waits behind EM202.
3. Return to **F1** and click **+ 5 sec** until EM202 takes a runway. Press **F2**, then **4** to inspect the free-runway count.
4. Return to **F1**, select **Rain**, then **Undo**. Press **F2**, then **5** and **Previous** to show the restored checkpoint.
5. Press **F3** and compare topics **1** and **2**. The newest flight becomes the list head while the oldest routine request stays at the front of its queue.

## What the C code implements

| Structure | Representation and operation | Algorithm cost |
| --- | --- | --- |
| Aircraft and gates | Singly linked lists in fixed pools. Index zero is the null link. Bypassing a departing node changes the incoming link. | O(n) lookup, O(1) relink, O(g) gate scan |
| Arrival and departure queues | Two arrays with front and count. A modulo calculation locates the next write slot. | O(1) enqueue, peek and dequeue |
| Emergency priority queue | A stable binary max-heap. Critical outranks urgent. The lower ticket wins equal priorities. | O(log n) insert and extract, O(1) peek |
| Available runways | A circular queue with front, rear and count. Assignment removes an ID, route completion returns it. | O(1) take and return |
| Undo and redo | Two bounded LIFO stacks copy the airport, including the simulation clock. A new command clears redo. | O(1) index change plus O(S) copy for S state bytes. On overflow shift the 15 retained snapshots. |

The displayed costs describe the named operations. Validating an ID and finding an unused pool slot also take scans. Recording a teaching event copies state for playback. Array indices keep the links valid after copying and avoid heap allocation for aircraft.

The live demo starts with seven flights. Add more manually or use Reset to replay. Each route takes 14 simulated seconds in clear weather, 19 in rain or 24 in fog when weather stays constant. After 12 seconds parked, the flight requests departure. Average wait includes queued arrivals and departures. Routine landings alternate with departures when both are eligible. Emergencies take the next eligible landing. A full terminal allows departures to free gates.

The model holds 24 active aircraft, six gates, two runways, 16 checkpoints per stack and the latest 160 operation records. The stack diagram shows the top five. Flight records and history reset on exit. Taxi routes are schematic. This is a classroom simulation.

## Source and tests

- [desktop/airport.h](desktop/airport.h) defines the state, structures and snapshots.
- [desktop/airport.c](desktop/airport.c) implements the scheduler, five data structures, event recorder and 56 guided steps.
- [desktop/main.c](desktop/main.c) draws the airport and controls input, scaling and playback.
- [desktop/diagrams.h](desktop/diagrams.h) draws the animated structure views. [desktop/practice.h](desktop/practice.h) contains the worked questions.
- The included AeroPanel fonts are distributed under [their font license](public/FONT-LICENSE.txt). Raylib is distributed under the zlib license.

Run `make test` to exercise the engine without a graphics library. With GCC alone use

    gcc -std=c11 -O2 desktop/tests/engine.c desktop/airport.c -o engine-test
    ./engine-test

On Windows run .\engine-test.exe. The separate [render test](desktop/tests/render.c) needs a graphical environment and Raylib. Compile it in place of desktop/main.c with the same flags and desktop/airport.c. It runs scripted interactions and exports PNGs in the working directory. Run it in an empty output folder with a copy of public.

The original root main.c, browser assets and film tools remain available for earlier users. They are outside the Raylib build. [Legacy build notes](docs/legacy-build.md) describe that edition.
