# AeroFlow · Airport & DSA in C11

[Launch AeroFlow](https://aeroflow-dsa.vercel.app/) · [Open the code lab](https://aeroflow-dsa.vercel.app/?lab=1)

## Start on Windows in VS Code

1. Extract the entire ZIP into a new folder. Open VS Code and select **File > Open Folder**. Select the folder containing **main.c**, **.vscode** and **public** together.
2. Run `gcc --version` in **Terminal > New Terminal**. If GCC is missing, follow the setup instructions under **Compile from VS Code** below.
3. Press **Ctrl+Shift+B** to compile and launch the desktop simulator. Choose **AeroFlow C11 - Build and run** if prompted. Close the running window before rebuilding.
4. Select **Flight guide**. The desktop app runs offline. Keep both fonts in **public** beside the executable.

The downloadable desktop bundle includes an unsigned x64 AeroFlow.exe for immediate use. GitHub source downloads require compilation. The Windows build uses C11, includes the wide-character declarations and loads the optional DPI function at runtime for compatibility with older MinGW libraries.

If a tutorial shows `-std=c17`, use `-std=c11` instead. If the old error persists, confirm the open folder contains the updated platform.h and run `where.exe gcc` to check which compiler is first on your PATH.
![C simulator](docs/screenshots/c-dashboard.png)

Select **Flight guide** to follow AI302 from arrival to departure. The same C simulator draws the airport, dashboard, code lab and controls in the browser and on desktop.

On a phone, rotate to landscape or use **Zoom**. Tap **Pan**, drag to the panel you need, then tap **Use** to interact. **Fit** restores the overview. The arrows scroll inside the simulator. Tap a field to edit its contents using the phone keyboard.

## Run the browser build

Serve the public folder with a local static server, for example VS Code Live Server. Open public/index.html through the server. Direct file URLs prevent the browser from fetching the module and fonts. The precompiled module is included. Vercel serves public as static files.

To rebuild from the project root with Zig 0.13.0 as the C compiler driver, run

    zig cc -target wasm32-wasi -mexec-model=reactor -std=c11 -O3 -s -Wl,--export-dynamic -Wl,-z,stack-size=1048576 main.c -o public/airport.wasm

The source is C11. browser.h exposes the framebuffer and input functions. The HTML page loads the binary and fonts, displays the pixels, and passes time, touch, keyboard and mouse input to C. The small script there is browser integration. The queue ordering, aircraft motion, undo, guide, lessons and rendering stay in C. The public fonts are ASCII subsets of Liberation Sans renamed AeroPanel under the SIL Open Font License.

## Desktop build

The same source can run without a browser. Keep the public folder beside the desktop executable so it can find the fonts.

## Try it in two minutes

- Pause. Open **Flight queues**, select **Emergency landing**, and enter a unique flight number. Use Ctrl+A to select the text and Tab to move to the next one. Choose Critical and request landing. Open Flight queues again to check the new order.
- Select **Live simulator** to return to the top. **Undo** restores the airport before the command. **Back** and **Next step** inspect recorded operations. At the newest event Next step advances to the next change. **Go live** returns to the current simulation.
- Drag the airport to rotate. Use the wheel over the field to zoom, or outside the field to scroll. Try Follow, Tower, Gates, 2D map, Night and the weather selector. Escape closes a dialog or expanded view. Space toggles playback. Arrow keys and Page Up/Down scroll.
- Compare 24 seconds per route in clear weather with 34 in rain and 44 in fog. A parked plane waits 32 simulated seconds before requesting takeoff. Average wait includes waiting arrivals and departures.
- Open **DSA Visualizer**. Select a topic and step through it. Scroll down for the prediction question. **Live airport** shows the actual structures. **C code lab** has 50 worked steps with editable flight IDs and emergency priority. Its examples are teaching snippets, not a compiler. **Activity log** retains the newest 100 events.

## Follow AI302

AI302 waits ahead of 6E215. Reading the front leaves both in line. Clearing AI302 removes its request while keeping its active flight record. Gate A1 is reserved. Runway 09L takes the landing, so the next runway check starts at 27L. After parking, AI302 joins the departure line. Takeoff releases the gate and removes its record. The last two stages add an emergency and undo that command.

| Structure | C implementation in simulation.h | Cost |
|---|---|---|
| Linked list | head and next link aircraft by array index. Zero ends the chain. Gates use a second list. | Search O(n), change a known link O(1) |
| Queue | Separate arrival and departure arrays. Append at the rear and shift after removing the front. | Append O(1), remove O(n) |
| Priority queue | Insert a critical flight ahead of urgent flights, keeping equal priorities in order. | Insert O(n) |
| Circular queue | Rotate two fixed runway IDs with (r + 1) % 2 and skip a busy runway. | O(1) |
| Stack | Save up to 30 airport snapshots. Undo restores the latest one. | Copies one state per push or pop. At capacity the oldest snapshot is shifted out. |

A landing needs a free gate and runway. Emergencies take precedence at the next eligible landing. They cannot interrupt a plane in motion. Routine arrivals and departures alternate when both are eligible.

## Compile from VS Code

Open the extracted folder with **File > Open Folder**, then **Terminal > New Terminal**. Compile main.c only. The other modules are included as C headers. Run from this folder so the fonts can load.

**Windows** with MinGW-w64 GCC on PATH. If needed, install MSYS2, open its UCRT64 terminal, run `pacman -S --needed mingw-w64-ucrt-x86_64-gcc` and add `C:\msys64\ucrt64\bin` to your user Path. Restart VS Code and check `gcc --version`. Then in PowerShell run

    gcc -std=c11 -O2 main.c -o AeroFlow.exe -mwindows -lgdi32 -luser32 -lm
    .\AeroFlow.exe

**Linux** on Ubuntu or Debian

    sudo apt install build-essential libsdl2-dev
    gcc -std=c11 -O2 main.c -o AeroFlow -lSDL2 -lm
    ./AeroFlow

**Run the C tests** with GCC. On Windows launch .\check.exe in place of ./check. Tests write PPM screenshots to the current folder.

    gcc -std=c11 -O1 -DTEST main.c -lm -o check
    ./check

## Source and scope

- main.c handles dashboard controls, inputs, navigation and history.
- simulation.h manages flights, scheduling, snapshots and the seven-stage guide.
- airport.h projects the airfield, aircraft, cameras and weather in software. draw.h draws shapes and text.
- platform.h connects the renderer to Win32/GDI or SDL2. lessons.h holds the examples. test.h exercises the renderer and simulation.
- stb_truetype.h is a third-party C font rasterizer with its license inside. Use only the bundled trusted AeroPanel fonts. Their license is in public/FONT-LICENSE.txt.

The shared layout scales from a 1320 by 850 canvas. It recreates the web dashboard with new graphics and native input. The live state is in memory and resets on exit. The simulator holds 95 active flights, two runways and six gates. Long diagram rows are abbreviated. This is an educational simulation.

