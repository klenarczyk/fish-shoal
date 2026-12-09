# Fish Shoal Simulation

A 3D multi-species Boids simulation in C++17 with CUDA acceleration, zero-copy CUDA–OpenGL interop rendering, and a pure CPU fallback backend.

![Fish Shoal Simulation Demo](docs/demo.gif)

---

## Project Structure

```text
├── assets/                                 # Fish shaders
├── external/                               # GLFW, GLAD, GLM, Dear ImGui
├── src/
│   ├── main.cpp
│   ├── Application/                        # Window lifecycle, main loop, input handling
│   ├── Core/                               # Shared data structures (HostFishData, parameters, timings, rays)
│   ├── Rendering/                          # OpenGL renderer, orbit camera
│   └── Simulation/
│       ├── Simulation.h / .cpp             # Simulation controller, backend wrapper
│       ├── GPU/
│       │   ├── BoidsGPU.cuh / .cu          # Main boid steering CUDA kernel
│       │   └── SpatialGridGPU.cuh / .cu    # Spatial grid CUDA kernels
│       └── CPU/                            # CPU spatial grid, steering
```

---

## Command-Line Options

| Flag | Description
| --- | --- |
| `-h`, `--help` | Print command-line options and exit |
| `-c`, `--count <num>` | Set the fish count (default: 10 000) |
| `--gpu` | Run simulation using the GPU backend |
| `--cpu` | Run simulation using the CPU backend |

---

## Controls

| Input | Action |
| --- | --- |
| **Left Mouse Drag** | Orbit camera around the tank |
| **Right Mouse Drag** | Repel fish away from the cursor ray |
| **Mouse Scroll Wheel** | Zoom camera in / out |
| **F1** | Open simulation controls |
| **Space** | Pause / Resume |
| **Simulation controls** | Change simulation / species params & View performance |