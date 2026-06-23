# 3D Audio

Interactive 3D spatial audio demo for stereo speakers.

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/3daudio
```

## Controls

- **Top view** — drag sources on the floor (X/Z)
- **Scroll wheel** over top view — change height
- **Shift + drag** — height
- **Side view** — read height vs depth at a glance
- **Presets** — Front, Behind, Left, Right, Above, Below
- **Sliders** — precise X, Y, Z, volume per source

## Spatial model

- **VBAP** panning on a ±45° speaker arc
- **Front** — centred phantom image (not louder)
- **Behind** — attenuated, mono, delayed, slightly dark
- **Height** — per-band stereo imaging + floor/ceiling reflections
- **Smoothed** parameters (~18 ms) for click-free dragging
- **Level** from horizontal distance only
