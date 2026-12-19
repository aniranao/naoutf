# naoutf

Unicode library, what do you want?

This library ***WAS WRITTEN for educational purpose*** and has its scope.

## C++, python version & Unicode version

This library required C++17.

Tested compiler: clang (LLVM 23), gcc (GCC 16), MSVC (MSVC 19)

Python required >=3.12 but Python I hasn't tested yet.

Lua? Lua >= 5.3, in directory `gen_lua/` (exp).

Unicode version: 18.0.0
(grapheme break applied with this version, [UAX#29 Revision 49](https://www.unicode.org/reports/tr29/#Modifications))

Unicode version can check via macros `NAOUTF_NATIVE_UNICODE_VERSION_MAJOR`, `NAOUTF_NATIVE_UNICODE_VERSION_MINOR`, and `NAOUTF_NATIVE_UNICODE_VERSION_PATCH` (as integer) in `naoutf/Definition.h`.
note: `NAOUTF_NATIVE_UNICODE_VERSION_*` are this library was designed for that version.
For the UCD? Sorry...

## Build

This project bumbled Unicode UCD and all needed generated headers by default.  
So, just `cmake -B build && cmake --build build`

If you want change Unicode UCD file, or re-create generated headers, read Makefile.

```sh
rm ./unicode/* # UCD here
rm ./gen2/* # generated headers here
# DO NOT DELETE ./gen/*! (scripts in here)

make gen # or make unicodedata && make gen
```

***DO NOT USE `build` FROM MAKEFILE IF YOU HASN'T READ IT!***

## Stuff

- [x] character width in terminal
- [x] grapheme break

## AI notes

Yup, this project has AI usage.
AI use for:

- Python scripts
- Tests
- Bugs in C++ code

## Thanks to

- [libgrapheme](https://libs.suckless.org/libgrapheme/)
- [The LLVM Project](https://github.com/llvm/llvm-project)

## License

[./LICENSE]

All licenses which project uses and provides in [LICENSE](./LICENSE).

The MIT License, Unicode license v3, ISC License (steal code (gen table in `gen/`) from [libgrapheme](https://libs.suckless.org/libgrapheme/)), Apache-2.0 WITH LLVM-exception (Endian in `include/naoutf/Endian.h`) from The LLVM Project (`llvm/include/llvm/ADT/bit.h`)
