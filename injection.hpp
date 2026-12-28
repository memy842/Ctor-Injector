#pragma once

#include <dlfcn.h>
#include <cstring>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include "finder.hpp"
#include "ctor_errors.hpp"

void ProcessInject(pid_t pid, const char* module, err_code& err); //must call after ProcAttach
inline bool ProcessAttach(pid_t pid, err_code& err); //uses ptrace and waitpid
inline void ProcessDetach(pid_t pid);