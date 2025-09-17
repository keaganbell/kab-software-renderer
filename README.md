# Overview
This project tries out a work flow similar to [Sean Barrett](https://github.com/nothings/stb). *kab.h* attempts to replace and expand on the C standard library, adding thins like growable memory arenas, length-based strings, and platform abstraction. The actual program is a simple software renderer which can render arbitrarily scaled and rotated bitmaps. It also includes *kab_quick_font.h* which was separately generated to include font bitmaps in static memory so that the data is baked into the executable. Using this avoids shipping extra font files or depending on searching for font files on the OS.

## Build
To build the program, you need to have the msvc compiler for now. Just cd to the root directory and call *build.bat*. You need to have the visual studio magic sauce setup, so edit the command below to your *vcvarsall.bat* directory. You should end up with *run.exe* in the build folder. Just double click that and you should see something similar to the screenshot below.
```
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 && build.bat
```

![Screenshot](screenshot.png)