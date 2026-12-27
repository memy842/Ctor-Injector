#include <iostream>
#include <dirent.h>
#include <fstream>
#include <filesystem>
#include <dlfcn.h>
#include <cstring>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include "finder.hpp"
#include "ctor_errors.hpp"

namespace fs = std::filesystem;

void ProcessInject(pid_t pid, const char* module, err_code& err); //must call after ProcAttach
inline void ProcessAttach(pid_t pid, err_code& err); //uses ptrace and waitpid
inline void ProcessDetach(pid_t pid);