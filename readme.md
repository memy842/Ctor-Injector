# Ctor - Command line injector V1.1

Lightweight command line tool for dynamic library injections.
Currently supports linux only, planning to support windows!

## Requirements
- CMake
- C++17 Compiler
- Linux x86-64 (Only tested on SteamOS..)

## Features
- **Process Discovery**: Search for running processes via --list
- **Library Injection**: Injects dynamic libraries via --inject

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


