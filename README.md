# Geometric algorithms

## Facility location

Computes the **smallest enclosing circle** of a set of 2D points and displays
it in an interactive window.

### Files

| File | Purpose |
|---|---|
| `Facility location/points.cpp` | `Point` struct, random uniform/clustered point generation |
| `Facility location/enclosingCircles.cpp` | `Circle` struct and the smallest enclosing circle algorithm (randomized incremental: expected O(n), O(n³) worst case) |
| `Facility location/planeView.cpp` | Qt6 `PlaneWidget`: interactive 2D plot of points and circle |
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
| Pan | Left-drag |
| Zoom (around cursor) | Mouse wheel |
| Reset view | `R`, `Home`, or double-click |

The view auto-fits the points and circle on startup. Red dots are input points,
blue circle is the smallest enclosing circle, and the blue dot is its center.
