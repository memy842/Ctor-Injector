#include "finder.hpp"

std::string GetProcName(pid_t pid, err_code& err) {

    fs::path p("/proc/" + std::to_string(pid));

    if (!fs::is_directory(p)) {
        err = PROC_NOT_FOUND;
        return "Invalid";
    }

    std::error_code ec;
    p = fs::read_symlink(fs::path(p / "exe"), ec);

    if (ec) {
        if (ec == std::errc::permission_denied) err = PERM_DENIED;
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

uintptr_t GetModuleBase(pid_t pid, const char* module, err_code* err) {

    if (err) *err = UNKNOWN;
    fs::path p("/proc/" + std::to_string(pid) + "/maps");

    std::ifstream is(p);

    if (!is.is_open()) {
        if (err) *err = PERM_DENIED;
        return 0;
    }

    char buffer[1024];
    while (is.getline(buffer, sizeof(buffer))) {
        if (std::strstr(buffer, module)) {

            std::string str(buffer);
            size_t i = str.find('-');
            uintptr_t base = std::stoull(str.substr(0, i), nullptr, 16);
            if (err) *err = OK;
            return base;

        }
    }
    if (err) *err = RESOLVE_FAIL;
    return 0;
}

void ProcDumper(const char* prefix) {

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

        if (std::string_view(target.filename().c_str()).contains(prefix)) {
            counter++;
            pid = std::stoi(proc.path().filename());
            std::cout << "(" << counter << ") '" << target.filename().c_str() << "' >> Process ID: " << pid << "\n";
        }
    }

    if (!counter) {
        std::cout << "Zero processes found.\n";
    }
}

int ProcFinder(const char* prefix, err_code& err) {

    fs::path me("/proc");
    std::error_code ec;
    int pid = -1;
    err = UNKNOWN;
    
    for (auto proc : fs::directory_iterator(me, fs::directory_options::skip_permission_denied, ec)) {
        
        const char *name = proc.path().filename().c_str();
        if (name[0] < '0' || name[0] > '9') {
            #ifdef debug
            std::cout << proc.path().c_str() << ": not a process\n";
            #endif
            continue;
        }

        fs::path sym_path(proc.path() / "exe");

        #ifdef debug
        std::cout << sym_path.c_str() << ": ";
        #endif

        fs::path target = fs::read_symlink(fs::path(proc.path() / "exe"), ec);

        if (ec || !fs::is_directory(proc.path(), ec)) {
            #ifdef debug
            std::cout << "caught error: " << ec.message() << '\n';
            #endif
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
        #ifdef debug
        std::cout << target.c_str() << '\n';
        #endif
    }
    
    if (pid == -1) err = PROC_NOT_FOUND;

    return pid;
}

#ifdef _WIN32
std::string_view suffix = ".dll";
#elifdef __linux__
std::string_view suffix = ".so";
#endif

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
    int i = file.size() - suffix.size();

    if (file.substr(i) != suffix) {
        err = FILE_NOT_DL;
        return false;
    }

    return true;
}