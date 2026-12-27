#include <iostream>
#include <string_view>
#include "injection.hpp"
#include "finder.hpp"
#include "ctor_errors.hpp"

struct Flag {
    std::string_view name;
    bool& set;
};

const char* arg0;

bool help = false;
bool skip = false;
bool insensitive = false;

constexpr const Flag flags[] = {
{"--help", help},
{"-h", help},
{"--insensitive", insensitive},
{"-i", insensitive},
{"-y", skip}
};

void Help();
int List(const char* prefix);
int Inject(const char* prefix, const char* path);
void StuckCout();