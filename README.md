# Faculty package: Smart Water Network

## Quick start
- Browser demo: open `index.html`; choose a failure tool, click a pipe, and use Reset between cases. It runs offline using included vendor files.
- C++ algorithms: install a C++17 compiler. In PowerShell run `cd cpp-core`, `g++ -std=c++17 -O2 -Wall -Wextra water_network.cpp -o water_network.exe`, then `./water_network.exe dual-failure`.
- Scenarios: `leak`, `hospital-cut`, `dual-failure`.

## Package contents
- `cpp-core/`: standalone algorithm implementation.
- `data/network.json`: readable baseline synthetic dataset reference (the current C++ demo embeds the same values).
- `diagrams/`: editable draw.io architecture reconstruction and existing PNG illustration.
- `docs/`: faculty project guide and demo/assessment guide.
- `results/`: captured build and scenario output for reproducibility.
- `paper/`: included LaTeX paper source and bibliography.

## Important model boundary
This is a minimal working educational prototype. Capacities, demands, costs, populations, and repair benefits are synthetic. Max-flow is graph capacity allocation. There is no hydraulic solver, pressure/head calculation, pipe roughness, elevation model, or calibration. Do not use for real water operations. See `docs/PROJECT_GUIDE.md`.

## Architecture source provenance
The exact draw.io download mentioned in the referenced ChatGPT chat was not present among accessible project files. `diagrams/smart_water_network_architecture.drawio` is an editable reconstruction based on the architecture description in that conversation, not the recovered original. `diagrams/architecture.png` is the pre-existing project PNG.

## Portability
No Python packages or external downloads are needed. For C++ compilation, a C++17 compiler such as GCC/MinGW or Clang is required. Browser experience requires WebGL support. Extract the ZIP before opening files.
