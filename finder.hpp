#pragma once

#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstring>
#include "ctor_errors.hpp"

namespace fs = std::filesystem;

inline err_code dummy;

pid_t ProcFinder(const char* prefix, err_code& err = dummy);
int ProcDumper(const char* prefix = ""); //returns count
uintptr_t GetModuleBase(pid_t pid, const char* module, err_code& err = dummy);
std::string GetProcName(pid_t pid, err_code& err = dummy);
std::string GetLibName(const char* path);
bool IsDlPathValid(const char* _path, err_code& err = dummy);
