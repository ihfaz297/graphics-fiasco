# Walkthrough: Card Punching & Entry

Scene 4 of a Dhaka Metro Rail simulation, in C++ with OpenGL and GLUT.
Everything is in one file: `card_punching_entry.cpp`.

![Demo](docs/demo.gif)

**Contents:** [Run it](#1-run-it) · [What you will see](#2-what-you-will-see) · [Coordinates](#3-the-coordinate-system) · [Code map](#4-code-map) · [How the animation works](#5-how-the-animation-works) · [Change something](#6-change-something) · [Demo script](#7-five-minute-demo-script) · [Questions](#8-questions-you-may-be-asked) · [Problems](#9-if-something-goes-wrong)

## 1. Run it

There are no keys to press. The animation starts by itself and repeats about every 28 seconds.
Close the window to stop it.

### Code::Blocks (Windows)

1. Set up freeglut or GLUT for Code::Blocks, as for your lab work.
2. Choose **File > New > Project > GLUT project** and finish the wizard.
3. Delete everything in the generated `main.cpp` and paste in `card_punching_entry.cpp`.
4. Open **Project > Build options > Linker settings** and check that these are listed:
   `freeglut` (or `glut32`), `opengl32`, `glu32`.
5. Press **F9** to build and run.

### Visual Studio (Windows)

1. Choose **Create a new project > Console App (C++)**.
2. Open **Project > Manage NuGet Packages**, search for a freeglut package and install it.
3. Replace the generated `.cpp` contents with `card_punching_entry.cpp`.
4. If Visual Studio complains about `pch.h`, set
   **Properties > C/C++ > Precompiled Headers** to **Not Using Precompiled Headers**.
5. Press **Ctrl+F5**.

### Linux

```bash
sudo apt install g++ freeglut3-dev
```

```bash
g++ card_punching_entry.cpp -o card_punching_entry -lglut -lGLU -lGL
```

```bash
./card_punching_entry
```

## 2. What you will see

![Stages](docs/stages.png)

The pictures read left to right, top to bottom.

| Time | State in the code | What happens | Look at |
|---|---|---|---|
| 0-5 s | `APPROACHING` | The man walks in from the left | Legs and arms swing, then slow down |
| 5-5.7 s | `STOPPING` | He stands still at the reader | Reader is blue, gate 1 arrow is dark |
| 5.7-7.1 s | `CARD_PUNCHING` | He raises his arm until the card touches the reader | The card in his hand |
| 7.1-9.3 s | `CARD_VALIDATED` | The card is accepted and he lowers his arm | Reader turns green with a tick, arrow lights up, door stripe turns green |
| 9.3-10.6 s | `GATE_OPENING` | The two glass doors slide apart | Doors to the left of gate 1 |
| 10.6-14.7 s | `ENTERING` | He turns and walks through | He gets smaller as he moves away |
| 14.7-16 s | `GATE_CLOSING` | The doors close behind him while he keeps walking | Reader and stripe reset when the doors have shut |
| 16-26.5 s | `MOVING_TO_PLATFORM` | He walks to the platform doorway and leaves to the right | Train behind the doorway |
| 26.5-28.5 s | `WAITING_TO_RESTART` | Short pause, then it repeats | Empty lane |

## 3. The coordinate system

- X goes from 0 (left) to 100 (right). Y goes from 0 (bottom) to 60 (top).
- `resizeWindow()` sets this with `gluOrtho2D(0, 100, 0, 60)`, so numbers from the graph go straight into the code.
- The plotted graph is `metro_graph.png`. Every point is listed in `metro_graph.txt`.

| Object | Position on the graph |
|---|---|
| Sign board | (44, 50) to (80, 57) |
| Columns | x = 29-34, 54-59 and 71-76 |
| Gate 1 front | (32, 0) to (40, 16) |
| Gate 1 card reader | (34, 12) to (38, 14) |
| Gate 2 and gate 3 fronts | start at x = 54 and x = 76 |
| Man's head when he taps the card | centre (20, 34), radius 5 |
| Man's hand when he taps the card | (36, 14) and (35, 12) |

**Added for the animation, not on the plotted graph:** the sliding glass doors, the platform doorway with the
train, the man's lower legs, the card, and the colours and small details. The graph cuts the man off at y = 0,
so his full legs show only when he is further away.

## 4. Code map

The file runs in this order: constants, animation variables, basic shapes, station, gates, waiting
passengers, main character, animation, window setup, `main()`.

### Basic shapes

`drawRectangle()`, `drawQuad()`, `drawTriangle()`, `drawThickLine()`, `drawRectangleOutline()`,
`drawEllipse()` and `drawCircle()` are the building blocks for everything else.

### Objects

The code has no comments, so the object IDs are listed here instead.

| SL# | Object | Function | Object ID |
|---|---|---|---|
| 1 | Floor | `drawFloor()` | Obj-001 |
| 2 | Ceiling | `drawCeiling()` | Obj-002 |
| 3 | Ceiling lights | `drawCeilingLights()` | Obj-003 |
| 4 | Side walls | `drawSideWalls()` | Obj-004 |
| 5 | Back wall | `drawBackWall()` | Obj-005 |
| 6 | Platform and train | `drawPlatformBeyondDoorway()` | Obj-006 |
| 7 | Platform doorway | `drawPlatformDoorFrame()` | Obj-007 |
| 8 | Columns | `drawStationColumns()` | Obj-008 |
| 9 | Windows | `drawStationWindows()` | Obj-009 |
| 10 | Entry sign | `drawEntrySign()` | Obj-010 |
| 11 | Plant | `drawPlant()` | Obj-011 |
| 12 | Gate cabinet | `drawGateStructure()` | Obj-012 |
| 13 | Card punching machine | `drawCardPunchingMachine()` | Obj-013 |
| 14 | Card reader | `drawCardReader()` | Obj-014 |
| 15 | Green arrow | `drawGreenIndicator()` | Obj-015 |
| 16 | Complete entry gate | `drawEntryGate()` | Obj-016 |
| 17 | Left gate | `drawLeftGate()` | Obj-017 |
| 18 | Fixed barrier | `drawFixedBarrier()` | Obj-018 |
| 19 | Sliding gate doors | `drawSlidingGateDoors()` | Obj-019 |
| 20 | Waiting men | `drawStandingMan()` | Obj-020 |
| 21 | Woman | `drawWoman()` | Obj-021 |
| 22 | Main man | `drawMan()` | Obj-022 |
| 23 | Man's head | `drawManHead()` | Obj-023 |
| 24 | Man's body | `drawManBody()` | Obj-024 |
| 25 | Man's arms | `drawManArms()` | Obj-025 |
| 26 | Man's legs | `drawManLegs()` | Obj-026 |
| 27 | Backpack | `drawBackpack()` | Obj-027 |
| 28 | Metro card | `drawMetroCard()` | Obj-028 |

`drawStationBackground()` groups the station parts. `drawCompleteScene()` draws everything in the right order.

### Animations

| SL# | Animation function | Applied to | Animation ID |
|---|---|---|---|
| 1 | `animateManApproaching()` | Man walking in | A-001 |
| 2 | `animateManStopping()` | Man standing still | A-002 |
| 3 | `animateCardPunching()` | Arm and card | A-003 |
| 4 | `animateCardValidation()` | Arm going down after the reader accepts the card | A-004 |
| 5 | `animateGateOpening()` | Gate doors | A-005 |
| 6 | `animateManEntering()` | Man going through the gate | A-006 |
| 7 | `animateGateClosing()` | Gate doors | A-007 |
| 8 | `animateManMovingToPlatform()` | Man walking to the platform | A-008 |
| 9 | `animateWalkingMan()` | Man's position when walking away | A-009 |
| 10 | `animateWalkingSteps()` | Leg and arm swing | A-010 |

## 5. How the animation works

1. `handleAnimationTimer()` runs about every 16 ms and measures the time since the last frame.
2. It calls `updateAnimation()`, which runs the function for the current state.
3. That function changes a few variables. It draws nothing.
4. `displayScene()` redraws the scene using those variables.

| Variable | Range | Controls |
|---|---|---|
| `manX`, `manY` | graph units | Position of his feet |
| `walkCycle` | 0 to 2π | Where he is in a step |
| `walkStrength` | 0 to 1 | How far his arms and legs swing |
| `armRaise` | 0 to 1 | Arm hanging (0) or touching the reader (1) |
| `turnAway` | 0 to 1 | Facing right (0) or away from us (1) |
| `gateOpening` | 0 to 1 | Doors closed (0) or open (1) |
| `cardAccepted` | true or false | Reader, arrow and door stripe colours |

**Depth.** The further up the floor he is, the smaller `calculateManScale()` makes him.
`drawCompleteScene()` also changes when he is drawn: in front of the gates, behind the gates, or behind the doorway wall.

**Why he can't walk through a closed gate.** `ENTERING` starts only when `gateOpening` has reached 1,
and `GATE_CLOSING` starts only when he has passed `GATE_CLEARED_Y`.

**If something slows down.** Movement uses real time, so its speed is the same on fast and slow computers.
After a long freeze, one frame moves at most 0.05 seconds of animation, so nothing jumps.

## 6. Change something

Most settings are constants at the top of the file.

| To do this | Change this |
|---|---|
| Make him walk to the platform faster | Increase `WALKING_SPEED` |
| Make him arrive faster | Lower `APPROACH_SECONDS` |
| Hold the card on the reader longer | Increase `CARD_HOLD_SECONDS` |
| Open and close the gate more slowly | Increase `GATE_MOVE_SECONDS` |
| Change the first window size | `WINDOW_WIDTH`, `WINDOW_HEIGHT` |
| Change his shirt colour | `glColor3ub` in `drawManBody()` |
| Move a waiting man | First number of his `drawStandingMan()` call |

**Try it:** set `GATE_MOVE_SECONDS` to `4.0f` and run again. The doors move slowly, and he still waits until they are fully open.

**To add an object:** write a function such as `drawBench()`, then call it from `drawStationBackground()`.
Things called later are drawn on top.

## 7. Five-minute demo script

1. **Show the graph (30 s).** Open `metro_graph.png`. "The scene is plotted from 0 to 100 and 0 to 60, and the code uses the same numbers."
2. **Run the program (60 s).** Name each step as it happens: approach, stop, tap, green tick, gate opens, enters, gate closes, platform.
3. **Match one object (60 s).** Find the card reader at (34, 12) on the graph. Then show `drawEntryGate(32, ...)` and
   `drawCardReader()`, which draws it at `left + 2`: 32 + 2 = 34.
4. **Show the states (60 s).** Open `enum AnimationState` and `updateAnimation()`. "Each state has its own function and decides when the next one starts."
5. **Change it live (60 s).** Set `GATE_MOVE_SECONDS` to `4.0f`, rebuild, and show the slower doors.
6. **Finish (30 s).** Resize the window to show that the scene keeps its shape.

## 8. Questions you may be asked

- **Why double buffering?** Each frame is drawn out of sight and then swapped in with `glutSwapBuffers()`, so it doesn't flicker.
- **Which transformations are used?** Translation, rotation and scaling, inside `glPushMatrix()` and `glPopMatrix()`, in `drawMan()`, `drawManLeg()`, `drawNearManArm()` and `drawMetroCard()`.
- **How do the legs swing?** `std::sin(walkCycle)` goes smoothly between -1 and 1. It is multiplied by an angle and passed to `glRotatef()`.
- **Why does movement start and stop smoothly?** `smoothProgress()` uses `t * t * (3 - 2 * t)`, which is slow at both ends.
- **How is a circle drawn?** As a polygon with 60 points placed using `cos` and `sin`, in `drawEllipse()`.
- **What does `glutTimerFunc()` do?** It calls a function once after a delay. The function sets the timer again, which makes a loop.

## 9. If something goes wrong

| Problem | Fix |
|---|---|
| `GL/glut.h: No such file or directory` | freeglut isn't installed, or its include folder isn't set |
| `undefined reference to glutInit` | Add the linker libraries from section 1 |
| `freeglut.dll was not found` | Copy `freeglut.dll` next to the `.exe` |
| Dark bars at the sides or top | Normal: they keep the scene from stretching |

## Other files

| File | What it is |
|---|---|
| `metro_graph.c` | C program that makes the plotted graph |
| `metro_graph.ggb` | The graph, for the [GeoGebra Graphing Calculator](https://www.geogebra.org/graphing) |
| `metro_graph.txt` | All points and the order to join them |
| `metro_graph.png` | Picture of the graph |
| `docs/` | Images used on this page |
