# Native UI and audio (15P.6–7)

The UI library is independent of the window backend and adds commands to the existing Eleeveon graphics DrawList. The layout is a vertical logical-pixel column with padding, spacing and truncation. The immediate-mode context supports panels, labels, buttons, checkboxes and sliders, stable control IDs, pointer capture and keyboard Tab/Enter/Space/Left/Right. The built-in original bitmap font covers Latin uppercase, digits and selected punctuation; lowercase is displayed as uppercase, unsupported characters as question marks. Windows/X11 adapters supply mouse coordinates and keyboard events. Controls are designed for non-overlapping layouts, with one coalesced pointer interaction per frame; full event queues, clipping, scroll views, text editing, international text shaping, font import, accessibility, DPI scaling and mobile touch adapters are future work. No Worlds interface has been migrated in this stage.

The audio library decodes RIFF PCM16 mono/stereo WAV clips through logical asset IDs, mixes up to 128 voices to stereo, allows looping and stopping, master/voice gain, sample-rate conversion by linear interpolation, and simple listener-relative positional panning and inverse-distance attenuation. It renders bounded buffers to memory without an audio device. The optional native output adapter uses Windows waveOut (winmm) or dynamically loads the Linux ALSA runtime (`libasound.so.2`); output is synchronous, with an upper bound of 30 seconds of samples per request. This is not a realtime streaming audio engine: background mixing, device changes, low-latency queues, environmental reverb, HRTF, compressed formats, audio lifecycle and full Worlds migration remain pending. The standalone UI demo plays a short test tone on click if audio was enabled in CMake. It catches output-device errors and continues running.

## Build (Windows UCRT64 or Linux)

```sh
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON -DELEEVEON_BUILD_NATIVE_AUDIO=ON
cmake --build build-native --parallel 1 --target eleeveon-native-ui eleeveon-native-audio
./build-native/eleeveon-native-ui
./build-native/eleeveon-native-audio
```

Append `.exe` on Windows. Use mouse or Tab/Enter for controls; Left/Right adjust the focused slider; Esc exits. The audio demo plays a left-panned tone followed by a right-panned tone. On Linux `eleeveon-native-audio null` tests the API without a physical speaker. Windows uses the default sound output. The graphics library continues to require a working OpenGL 3.3 context for native graphical demos. No Raylib dependency is required by these targets.

## Testing

Headless tests are available without either backend option. For Linux with Xvfb and the ALSA runtime, enable `ELEEVEON_TEST_NATIVE_GRAPHICS=ON` and `ELEEVEON_TEST_NATIVE_AUDIO=ON` alongside their corresponding build flags, then run `xvfb-run -a env MESA_GL_VERSION_OVERRIDE=3.3 ctest --test-dir build-native --output-on-failure` after building all targets. On Windows omit the Linux audio test flag and use the UI `--smoke` and audio demo separately. The eventual Studio should use these interfaces rather than directly invoking operating-system or Raylib functions.
