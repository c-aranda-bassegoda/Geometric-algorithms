# Geometric algorithms

## Facility location

Computes the **smallest enclosing circle** of a set of 2D points and displays
it in an interactive window.

### Files

| File | Purpose |
|---|---|
| `Facility location/points.cpp` | `Point` struct, random uniform/clustered point generation |
| `Facility location/enclosingCircles.cpp` | `Circle` struct and the smallest enclosing circle algorithm (randomized incremental: expected O(n), O(n³) worst case), with optional step snapshot recording for animation |
| `Facility location/planeView.cpp` | Qt6 `PlaneWidget`: animated, interactive 2D plot of points and circle |
| `Facility location/main.cpp` | Generates points, runs the algorithm, opens the window |

### Requirements

- A C++17 compiler (`g++`)
- Qt6 Widgets development files and `pkg-config`

On Fedora:

```bash
sudo dnf install qt6-qtbase-devel
```

### Build

```bash
cd "Facility location"
g++ -std=c++17 main.cpp -o facility $(pkg-config --cflags --libs Qt6Widgets)
```

### Run

```bash
./facility          # opens the Qt6 window
```

### Window controls

| Action | Control |
|---|---|
| Play / pause animation | `Space` |
| Step forward / back | `→` / `←` |
| Restart animation | `R` |
| New random points + rerun algorithm | `N` |
| Pan | Left-drag |
| Zoom (around cursor) | Mouse wheel |
| Reset view | `Home` or double-click |

The view auto-fits the points and circle on startup and plays the algorithm
step by step (one processed point every 0.4 s). Gray dots are points not yet
processed, red dots are processed points, the orange ring marks the point
currently being handled, and the blue circle is the current enclosing circle
(blue dot = its center). The status line reports whether the current point was
inside the circle or forced the circle to grow.
