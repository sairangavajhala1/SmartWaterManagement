# Smart Water Network Prototype

This C++ prototype implements the DAA core for the Smart Water Network Failure
Analysis and Repair Optimization System. It uses one fixed simulated city network
with a reservoir, two junctions, a hospital, a residential area, and an industrial
area.

## Algorithms demonstrated

- BFS: affected-area detection
- DFS: connected-component count
- Dijkstra: available shortest route to the hospital
- Edmonds--Karp: remaining maximum water flow
- Minimum Cut: critical pipeline edges
- Greedy: rapid repair priority
- Dynamic Programming: best repair combination within five repair hours

## Build and run

```powershell
cd src
g++ -std=c++17 -O2 -Wall -Wextra water_network.cpp -o water_network
.\water_network.exe dual-failure
```

Other scenarios:

```powershell
.\water_network.exe leak
.\water_network.exe hospital-cut
.\water_network.exe dual-failure
```

Use `dual-failure` for the main lecturer demonstration because it disconnects
the hospital and produces an observable supply shortage. All output values are
synthetic simulation data, suitable for a prototype but not a real municipal
water-network claim.
