# Roadmap

## High Priority
- Keyboard input — zoom in/out, pan, pause/resume via PS/2 IRQ1

## Medium Priority
- SIMD 2-wide rendering — SSE2 packed-double to compute two pixels per iteration
- Multiple color palettes — cycle between palettes with a keypress
- Adaptive `MAX_ITER` — scale iteration cap with zoom level for better deep-zoom detail
- Configurable zoom targets — table of interesting coordinates to cycle through

## Low Priority
- Julia set mode
- Palette phase animation — slowly shift color phase each frame
- ACPI power-off on quit
- SMP parallel rendering across CPU cores
