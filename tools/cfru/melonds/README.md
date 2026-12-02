# Platinum animation playback checks

The packed-cartridge regression runs on Linux with Python, ndspy, Unicorn and the ARM binutils. From the project root, run `python tools/cfru/test_bulk_animations.py build-extra-enhanced`. It checks the native move selection function, script dispatch, branch targets, motion traces, texture bounds and particle cleanup.

For full playback, save a melonDS state at the **Fight** prompt of a normal single trainer battle in the exact cartridge under test. Enable Battle Scene in Options and choose a battle where both active Pokémon can act. The test uses a temporary copy of the state, gives both battlers Tackle and records the start of each attack. For every installed replacement and side, the emulator opens and reads that move’s actual animation script and runs the DS renderer. The move-selection and generated physical/special IDs are checked independently in the packed-cartridge regression.

Build the headless melonDS 1.1 core once using the following commands, replacing the paths with your source and build locations. Its CMake target builds Teakra as a dependency.

```sh
cmake -S "$MELONDS_SOURCE" -B "$MELONDS_BUILD" \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_QT_SDL=OFF -DENABLE_OGLRENDERER=OFF \
  -DENABLE_JIT=OFF -DENABLE_LTO=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build "$MELONDS_BUILD" --target core -j 4
```

Run the sweep from the Platinum repository with a C++17 compiler, Python and ndspy.

```sh
python tools/cfru/sweep_animations.py \
  --build build-extra-enhanced --state "$FIGHT_MENU_STATE" \
  --melonds-source "$MELONDS_SOURCE" --melonds-build "$MELONDS_BUILD" \
  --jobs 8 --output /tmp/platinum-animation-results.json
```

Add `--include-retained` to exercise all 386 named animations, including preserved native DS scripts. Use repeatable `--move` arguments to replay particular replacement IDs, such as `--move 1046 --move 1100`. Each worker checks the entire script the cartridge loaded against the requested archive member. It then checks for completion within 2,400 frames and release of all 16 particle systems, outstanding animation tasks and sound tasks. The JSON report records the ROM SHA-256, elapsed animation frames, longest wait in frames, script word and opcode, live resource counts, and outcome for each move and side. A failed or unfinished case gives a nonzero exit status. The retail single-battle camera supplies the two viewpoints. The static test visits both outcomes of conditional branches that require other battle formats.
