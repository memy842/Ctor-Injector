#include <iostream>
#include <string_view>
#include "injection.hpp"
#include "finder.hpp"
#include "ctor_errors.hpp"

using CmdFn = int(*)(int argc, char** argv, int argi);

struct Cmd {
    std::string_view name;
    CmdFn Fn;
    const char* desc;
};

int Help(int argc, char** argv, int argi);
int List(int argc, char** argv, int argi);
int Inject(int argc, char** argv, int argi);
void StuckCout(char* arg0);
void DumpCmds(CmdFn single_dump = nullptr); //Dumps all commmands, unless a specific function is given