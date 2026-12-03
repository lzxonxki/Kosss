# Kosss

A small top-down 2D shooter for Godot 4.7, with all gameplay written in C++ (GDExtension).

## Play
Open `project.godot` in Godot 4.7 and press **F5**. The compiled DLL is already in `bin/`, so you don't need to build anything.

- **WASD**: move
- **Mouse**: aim
- **Left click (hold)**: shoot
- **R**: restart after game over

## Code
- `extension/src/shooter.h`, `shooter.cpp`: the `Player`, `Bullet`, `Enemy` and `Game` classes
- `extension/src/register_types.cpp`: registers the classes with Godot
- `extension/godot-cpp`: C++ bindings (git submodule, branch 4.5)
- `bin/kosss.gdextension`: tells Godot which DLL to load

## Build
You need Visual Studio with C++, Python and SCons (`python -m pip install scons`).

```
git submodule update --init --recursive
cd extension
python -m SCons platform=windows
```

The first build takes a few minutes (it compiles godot-cpp). Close Godot before rebuilding, or the DLL may be locked.
