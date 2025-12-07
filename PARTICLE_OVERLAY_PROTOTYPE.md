# Particle Overlay Prototype

## Concept

A VST plugin that renders particle effects (water droplets) that extend beyond the plugin window bounds. The effect creates the illusion of water dripping off the bottom edge of the plugin onto whatever is below it in the DAW.

## Architecture

### Core Approach

Rather than resizing/repositioning a window to track the plugin, use a single fullscreen transparent window as an overlay. The OpenGL viewport is set to the plugin's screen position for UI rendering, while particles render in full window space and can extend beyond.

### Components

**ParticleOverlay (TopLevelWindow + OpenGLRenderer)**
- Fullscreen transparent window
- Click-through (doesn't intercept mouse)
- Always on top
- Single stable OpenGL context
- Tracks plugin editor screen position via timer

**DripProcessor (AudioProcessor)**
- Pass-through audio (no processing for prototype)

**DripEditor (AudioProcessorEditor)**
- Spawns/owns the overlay
- Updates overlay with current screen bounds each frame
- Kills overlay on close

### Rendering Flow

```
1. Clear with transparent black
2. glViewport(0, 0, fullWidth, fullHeight) → render particles (can go anywhere)
3. glViewport(pluginX, pluginY, pluginW, pluginH) → render plugin UI
```

### Particle System (Simple)

- Emitter along bottom edge of plugin bounds
- Gravity-driven droplets
- Basic lifetime/fade
- No audio interaction for prototype

## Platform Considerations

| Platform | Transparency Method |
|----------|---------------------|
| Windows  | `SetLayeredWindowAttributes` or DWM composition |
| macOS    | `NSWindow.alphaValue` + `backgroundColor = clearColor` |

## Future BeatConnect Integration

This prototype validates the technique for eventual node-based exposure:

- **Overlay Emitter node** - defines where particles spawn relative to plugin bounds
- **Particle System node** - physics, appearance, lifetime
- **"Allow overflow" toggle** - on any visual node to route to overlay vs normal context
- **Shared overlay singleton** - multiple plugins share one overlay window

## Testing Priority

1. Basic window spawning + transparency
2. Plugin position tracking
3. Simple particle rendering
4. DAW compatibility (FL, Ableton, Reaper, Logic)
