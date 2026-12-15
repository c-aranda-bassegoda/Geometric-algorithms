# Geometric algorithms


| File | Purpose |
| `Facility location/points.cpp` | `Point` struct, random uniform/clustered point generation, ASCII plane display |
| `Facility location/enclosingCircles.cpp` | `Circle` struct and the smallest enclosing circle algorithm (randomized incremental: expected O(n), O(n³) worst case) |
| `Facility location/planeView.cpp` | Qt6 `PlaneWidget`: interactive 2D plot of points and circle |
| `Facility location/main.cpp` | Generates points, runs the algorithm, opens the window |
|---|---|
### Files
it in an interactive window.

Computes the **smallest enclosing circle** of a set of 2D points and displays

## Facility location


### Requirements
- A C++17 compiler (`g++`)

- Qt6 Widgets development files and `pkg-config`
On Fedora:

```bash
sudo dnf install qt6-qtbase-devel
```
### Build


```bash
g++ -std=c++17 main.cpp -o facility $(pkg-config --cflags --libs Qt6Widgets)
cd "Facility location"
```
### Run


```bash
```
./facility          # opens the Qt6 window

### Window controls

| Action | Control |
|---|---|
| Pan | Left-drag |
| Zoom (around cursor) | Mouse wheel |
| Reset view | `R`, `Home`, or double-click |

The view auto-fits the points and circle on startup. Red dots are input points,
blue circle is the smallest enclosing circle, and the blue dot is its center.
