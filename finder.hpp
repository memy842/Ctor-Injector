#pragma once

#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstring>
#include "ctor_errors.hpp"

namespace fs = std::filesystem;

pid_t ProcFinder(const char* prefix, err_code& err);
void ProcDumper(const char* prefix);
uintptr_t GetModuleBase(pid_t pid, const char* module, err_code* err = nullptr);
std::string GetProcName(pid_t pid, err_code& err);
std::string GetLibName(const char* path);
bool IsDlPathValid(const char* _path, err_code& err);
