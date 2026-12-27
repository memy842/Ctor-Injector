# Ctor - A Lightweight Command Line Inje**ctor** V1.1

Lightweight command line tool for dynamic library injections.
Currently supports linux only, planning to support windows!

## Requirements
- CMake
- C++17 Compiler
- Linux x86-64 (Only tested on SteamOS..)

## Features
- **Process Discovery**: Lists running processes by prefix.
e.g: `./ctor process_name`
Running executables with matching prefix will show up with their ID.
- **Library Injection**: Injects dynamic libraries into running processes.
e.g: `./ctor process_name /full/path/to/.dll`
Prefix must match one process, a confirmation prompt will appear before injection.

## Building the program
```bash
cmake -B build && cmake --build build
```
When running the program, use `./ctor --help` and learn from there.
The program works best with sudo/administrator permissions.

## Project Structure
`ctor.cpp/hpp`: Command-line handler
`finder.cpp/hpp`: Data lookup logic
`injection.cpp/hpp`: Injection logic
`ctor_errors.hpp`: Error strings


