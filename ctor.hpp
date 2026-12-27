#pragma once

#include <iostream>
#include <string_view>
#include "injection.hpp"
#include "finder.hpp"
#include "ctor_errors.hpp"

struct Flag {
    std::string_view name;
    bool& set;
};

void Help();
int List(const char* prefix);
int Inject(const char* prefix, const char* path);
inline void Hint();