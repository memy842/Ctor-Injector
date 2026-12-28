#pragma once

#include <iostream>
#include <string>
#include "injection.hpp"
#include "finder.hpp"
#include "ctor_errors.hpp"
#include <string_view>
#include "ctor.hpp"


enum class Op : unsigned char { //operation
    None,
    List,
    Inject,
};

struct Bool_Flag {
    std::string_view name;
    bool& set;
};

struct Enum_Flag {
    std::string_view name;
    Op op;
};

int Help(Op operation = Op::None);
int List(const char* prefix);
int Inject(const char* prefix, const char* path);
inline void Hint();
inline std::ostream& Log(std::ostream& out = std::cout);