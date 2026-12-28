#include "finder.hpp"

std::string GetProcName(pid_t pid, err_code& err) {

    fs::path p("/proc/" + std::to_string(pid));
    std::error_code ec;

    if (!fs::is_directory(p, ec)) {
        if (ec == std::errc::permission_denied
        || ec == std::errc::read_only_file_system) err = PERM_DENIED;
        else if (ec == std::errc::no_such_file_or_directory) err = FILE_NOT_EXIST;
        else err = UNKNOWN;
        return "Invalid";
    }


    p = fs::read_symlink(fs::path(p / "exe"), ec);

    if (ec) {
        if (ec == std::errc::permission_denied
        || ec == std::errc::read_only_file_system) err = PERM_DENIED;
        else if (ec == std::errc::no_such_file_or_directory) err = FILE_NOT_EXIST;
        else err = UNKNOWN;
        return "Invalid";
    }

    err = OK;

    return p.filename().string();
}

std::string GetLibName(const char* path) {
    fs::path p(path);
    return p.filename().string();
}

uintptr_t GetModuleBase(pid_t pid, const char* module, err_code& err) {

    err = UNKNOWN;
    fs::path p("/proc/" + std::to_string(pid) + "/maps");

    std::ifstream is(p);

    if (!is.is_open()) {
        err = PERM_DENIED;
        return 0;
    }

    char buffer[1024];
    while (is.getline(buffer, sizeof(buffer))) {
        if (std::strstr(buffer, module)) {

            std::string str(buffer);
            size_t i = str.find('-');
            uintptr_t base = std::stoull(str.substr(0, i), nullptr, 16);
            err = OK;
            return base;

        }
    }
    err = RESOLVE_FAIL;
    return 0;
}

int ProcDumper(const char* prefix) {

    if (!prefix) prefix = "";

    fs::path me("/proc");
    std::error_code ec;
    int counter = 0, pid = -1;
    
    for (auto proc : fs::directory_iterator(me, fs::directory_options::skip_permission_denied, ec)) {
    
        const char *name = proc.path().filename().c_str();
        if (name[0] < '0' || name[0] > '9') {
            continue;
        }

        fs::path sym_path(proc.path() / "exe");

        fs::path target = fs::read_symlink(fs::path(proc.path() / "exe"), ec);

        if (!fs::is_directory(proc.path(), ec)) {
            ec.clear();
            continue;
        }

        //can be nameless, filter them
        if (target.filename().string() != "" && std::string_view(target.filename().c_str()).contains(prefix)) {
            counter++;
            pid = std::stoi(proc.path().filename());
            std::cout << "'" << target.filename().c_str() << "' >> Process ID: " << pid << "\n";
        }
    }

    return counter;
}

int ProcFinder(const char* prefix, err_code& err) {

    fs::path me("/proc");
    std::error_code ec;
    int pid = -1;
    err = UNKNOWN;
    
    for (auto proc : fs::directory_iterator(me, fs::directory_options::skip_permission_denied, ec)) {
        
        const char *name = proc.path().filename().c_str();
        if (name[0] < '0' || name[0] > '9') continue;

        fs::path sym_path(proc.path() / "exe");

        fs::path target = fs::read_symlink(fs::path(proc.path() / "exe"), ec);

        if (ec || !fs::is_directory(proc.path(), ec)) {
            ec.clear();
            continue;
        }

        if (std::string_view(target.filename().c_str()).contains(prefix)) {
            if (pid != -1) {
                err = MULT_PROC_FOUND;
                return -1;
            }
            pid = std::stoi(proc.path().filename());
            err = OK;
        }
    }
    
    if (pid == -1) err = PROC_NOT_FOUND;

    return pid;
}

bool IsDlPathValid(const char* _path, err_code& err) {
    fs::path path(_path);
    std::error_code ec;

    if (!fs::exists(path, ec)) {
        err = FILE_NOT_EXIST;
        return false;
    }

    if (!fs::is_regular_file(path, ec)) {
        err = FILE_NOT_DL;
        return false;
    }

    std::string_view file(path.filename().c_str());

    #ifdef _WIN32
    std::string_view suffix = ".dll";
    #elifdef __linux__
    std::string_view suffix = ".so";

    size_t i = file.find(suffix); //checking if .so exists, and if its .so.
    if (i == std::string::npos || !file.ends_with(suffix) && file[i + 3] != '.') {
        err = FILE_NOT_DL;
        return false;
    }
    #endif

    return true;
}