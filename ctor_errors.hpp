#pragma once

enum err_code : unsigned int {
    OK,
    PROC_NOT_FOUND,
    MULT_PROC_FOUND,
    FILE_NOT_EXIST,
    FILE_NOT_DL,
    FILE_ALR_LOADED,
    PROC_ATTACH_FAIL,
    PROC_INJECT_FAIL,
    RESOLVE_FAIL,
    PERM_DENIED,
    UNKNOWN
};

struct ctor_error {
    err_code code;
    const char* desc;
};

constexpr const ctor_error errors[] {
{OK, "Success."},
{PROC_NOT_FOUND, "Given prefix doesn't match with any running processes."},
{MULT_PROC_FOUND, "Given prefix matched more than one process."},
{FILE_NOT_EXIST, "Given file path doesn't exist."},
{FILE_NOT_DL, "Given file path is not a dynamic library."},
{FILE_ALR_LOADED, "Already injected!"},
{PROC_ATTACH_FAIL, "Failed attaching to running process."},
{PROC_INJECT_FAIL, "Failed injecting into running process."},
{RESOLVE_FAIL, "Failed to resolve critical data."},
{PERM_DENIED, "Permission denied. Am I running on sudo/administrator?"},
{UNKNOWN, "Unknown error."}
};

inline const char* GetErrorString(err_code err) {
    for (auto error : errors) {
        if (err == error.code) {
            return error.desc;
        }
    }
    return "Failed to fetch error string.";
}