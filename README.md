<div align="center">

# Texu's Chip-8 Emulator

A CHIP-8 emulator in C++17, with a game library, search, and a window built on raylib.

<img width="960" height="600" alt="image" src="https://github.com/user-attachments/assets/ca696c99-2154-408d-9d3d-2ecb4d7d4497" />


</div>

---

I wrote this to learn how a processor works underneath the code: memory, bit manipulation, instruction decoding, and the loop that ties it all together. The emulator runs the standard CHIP-8 instruction set and comes with a small library browser so you can pick a game without touching the command line.

## Getting started

You need CMake 3.16+ and a C++17 compiler, either Visual Studio Build Tools or MinGW-w64. raylib and raygui are downloaded automatically during configuration.

```bash
cmake -B build
cmake --build build --config Release
```

Put your `.ch8` ROMs in a `roms/` folder next to the executable if the desired one does not come with my program by default, then run `build/Release/texu_chip8_emulator.exe` and pick a game.

## Controls

The original hex keypad is mapped onto the left side of a standard keyboard:

```
  CHIP-8        Keyboard
  1 2 3 C       1 2 3 4
  4 5 6 D   →   Q W E R
  7 8 9 E       A S D F
  A 0 B F       Z X C V
```

In the menu, use the arrow keys or the mouse, then press `Enter` or click to start. `Esc` goes back to the menu, and closes the program from the menu.

## How it works

Each cycle the CPU reads two bytes at the program counter, combines them into a 16-bit opcode, advances the counter, and dispatches on the top nibble. Instructions that share a prefix, like the `8XYN` arithmetic group, are decoded again by their last nibble.

Timers count down at 60 Hz, independent of the CPU speed, so games run at the right pace on any machine. Drawing uses XOR, which is why a sprite that overlaps another one reports a collision through `VF`.

Tested on Windows only!!!

## References

- [Cowgod's CHIP-8 Technical Reference](http://devernay.free.fr/hacks/chip8/C8TECH10.HTM), the best single source for the instruction set
- [raylib](https://www.raylib.com) for the window, input, and drawing
- [raygui](https://github.com/raysan5/raygui) for the menu widgets

## Neither AI was used in this project.
