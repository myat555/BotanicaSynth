# BotanicaSynth

A MIDI-triggered granular sampler plugin built with JUCE framework. BotanicaSynth allows you to load audio samples and manipulate them through granular synthesis with precise loop region control, all playable via MIDI.

## Features

### Core Functionality
- **MIDI Playability**: Trigger and sustain samples with MIDI note-on/off
- **Audio Sample Loading**: Load WAV, MP3, AIFF, FLAC, and OGG files
- **Interactive Waveform Display**: Visual feedback with draggable loop markers
- **Loop Region Control**: Define precise start/end points for looping
- **Granular Synthesis Engine**: Real-time granular processing with up to 128 concurrent grains

### Granular Synthesis Controls
- **Grain Size** (10ms - 2000ms): Control the length of individual grains
- **Grain Density** (0.1 - 100 grains/sec): Adjust how many grains trigger per second
- **Grain Position** (0.0 - 1.0): Set the center point for grain extraction
- **Grain Spread** (0.0 - 1.0): Randomize grain positions for texture
- **Grain Pitch** (0.25x - 4.0x): Pitch shift grains (±24 semitones)
- **Freeze**: Lock grain position for sustained textures
- **Reverse**: Play grains in reverse
- **Dry/Wet Mix** (0.0 - 1.0): Blend between original sample and granular output

### Master Controls
- **Master Gain** (-60dB to +12dB): Control overall output level
- **Loop Region Toggle**: Enable/disable loop region functionality
- **Granular Mode Toggle**: Switch between normal and granular playback

## User Interface

### Control Layout
![alt text](images/image.png)

### Interactive Waveform Features
- **Click anywhere**: Trigger playback from that position
- **Drag loop markers**: Adjust loop start/end points with visual feedback
- **Hover feedback**: Loop markers highlight on hover with resize cursor
- **Loop region overlay**: Blue translucent area shows active loop region
- **Playhead indicator**: Orange vertical line shows current playback position

## How It Works

### Normal Playback Mode
1. Load a sample using the "Load Sample" button or drag & drop
2. Press Play or trigger with MIDI note-on
3. Sample plays continuously (looping through loop region if enabled)
4. Release MIDI key or press Stop to stop playback

### Granular Mode
1. Enable "Granular" toggle
2. Adjust granular parameters (Size, Density, Position, Spread, Pitch)
3. Use Dry/Wet to blend between original sample and granular texture
4. Loop region automatically constrains grain extraction area

### Loop Region Workflow
1. Enable "Loop Region" toggle
2. Drag the green markers on the waveform OR use the sliders below
3. Playback automatically loops between these points
4. Granular grains are extracted only from the loop region

## MIDI Behavior

### Note-On (Key Press)
- Starts playback from loop start (if enabled) or beginning
- Sample sustains while key is held
- Multiple notes can trigger polyphonically (same sample)

### Note-Off (Key Release)
- Immediately stops all audio
- Clears all active granular grains
- No tail or release phase

## Technical Details

### Audio Processing
- **Sample Rate**: Adapts to host sample rate
- **Max Grain Count**: 128 concurrent grains
- **Grain Envelope**: Hanning window for smooth fade in/out
- **Interpolation**: Linear interpolation for smooth playback
- **Dry/Wet Mixing**: Independent dry and wet buffers mixed in real-time

### Loop Region Behavior
- When enabled, playback always starts from loop start
- Automatic wrap-around at loop end point
- Granular grains respect loop boundaries
- Stop button resets playhead to loop start

### File Support
- **Audio Formats**: WAV, AIFF, MP3, FLAC, OGG
- **Drag & Drop**: Direct file drop onto waveform
- **File Browser**: Standard file picker dialog

## Building from Source

### Requirements
- JUCE Framework (included as submodule)
- C++17 compatible compiler
- CMake or Projucer

### Build Instructions
1. Clone the repository with submodules:
   ```bash
   git clone --recursive [repository-url]
   ```

2. Open the `.jucer` file in Projucer or use CMake:
   ```bash
   mkdir build && cd build
   cmake ..
   make
   ```

3. The plugin will be built in VST3, AU, and Standalone formats

## Usage Tips

### Creating Ambient Textures
- Enable Granular mode
- Set Grain Size: 200-500ms
- Set Density: 5-15 grains/sec
- Increase Spread: 0.3-0.6
- Dry/Wet: 80-100% wet

### Rhythmic Glitches
- Enable Granular mode
- Set Grain Size: 10-50ms
- Set Density: 30-80 grains/sec
- Low Spread: 0.0-0.2
- Experiment with Reverse

### Pitched Textures
- Use loop region to isolate a tonal section
- Enable Freeze to lock position
- Adjust Grain Pitch for harmony
- Increase Density for fuller sound

### Live Performance
- Load multiple instances for different samples
- Map MIDI controllers to Dry/Wet and Master Gain
- Use loop region to isolate interesting sections on-the-fly
- Assign MIDI keyboard ranges to different instances

## Color Scheme

- **Primary (Cyan)**: `#00AAFF` - Waveform, loop region overlay
- **Secondary (Orange)**: `#FF6B35` - Playhead, Dry/Wet, Master Gain
- **Accent (Green)**: `#00FF88` - Loop markers
- **Background**: `#0D0D0D` - Main background
- **UI Elements**: `#1A1A1A` / `#2A2A2A` - Panels and controls

## Keyboard Shortcuts

- **Spacebar**: Play/Pause toggle
- Click waveform: Trigger from position

## Version History

### Current Version
- MIDI-triggered playback with sustain
- Granular synthesis with dry/wet mixing
- Interactive loop region with draggable markers
- Master gain control
- Stop button with smart playhead reset

## Known Limitations

- Single sample per instance
- No multi-sampling or velocity layers
- No built-in effects (reverb, delay, etc.)
- Granular processing increases CPU usage with higher density

## License

In Progress

## Credits

Built with JUCE Framework
Developed by Myat Bhone San

## Support

For issues, feature requests, or questions, please reach out!