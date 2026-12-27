#include "ctor.hpp"

int main(int argc, char** argv) {

    arg0 = argv[0];

    if (argc < 2) {
        StuckCout();
        return 2;
    }

    const char* prefix = 0;
    const char* path = 0;

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-') {
            if (!prefix) prefix = argv[i];
            else if (!path) path = argv[i];
            else {
                std::cout << "Too many arguments.\n";
                StuckCout();
                return 2;
            }
            continue;
        }
        for (auto flag : flags) {
            if (flag.name == argv[i]) {
                flag.set = true;
            }
        }
    }

    if (help) {
        Help();
        return 0;
    }

    if (!prefix) {
        std::cout << argv[0] << ": No arguments given.\n";
        StuckCout();
        return 2;
    }

    if (!path) return List(prefix);
    return Inject(prefix, path);


    return 2;
}

void Help() {

    std::cout
        << "Command: " << arg0 << " <flags> <argument_1> <argument_2>\n\n"
        <<
R"(Accepts flags and arguments in any order, ignores unrecognized flags.


First given argument expects the name of the process' executable, or a prefix/substring of it.
Second given argument expects the full file path of a dynamic library file to inject.

Passing one argument lists matching processes.
Passing two arguments searches for one process to inject the dynamic library to.

Note: This tool works best with sudo/administrator permissions.
List of flags:

-h, --help            Shows this helpful message.
-y                    Skips [y/n] confirmation after resolving the arguments.
-i, --insensitive     Disables case-sensitivity for process lookups.
)";
}

int List(const char* prefix) {
    ProcDumper(prefix);
    return 0;
}

int Inject(const char* prefix, const char* path) {

    err_code err;

    //std::cout << "Searching for '" << argv[2] << "'..\n";
    pid_t pid = ProcFinder(prefix, err);

    if (err != OK) {
        std::cout << GetErrorString(err) << "\n";
        return 2;
    }

    if (!IsDlPathValid(path, err)) {
        std::cout << GetErrorString(err) << "\n";
        return 2;
    }

    std::string proc = GetProcName(pid, err);
    std::string lib_name = GetLibName(path);

    std::cout << "Process: '" << proc
    << "'\nLibrary: '" << lib_name << "'\n";

    if (GetModuleBase(pid, lib_name.c_str())) {

        std::cout << "Already injected!\n";
        return 0;
    }

    if (!skip) {
        std::cout << "Continue? [y/n]\n";

        std::string str;
        std::getline(std::cin, str);
        if (str.size() != 1 || std::tolower((unsigned char)str[0]) != 'y')  {
            std::cout << "Aborted.\n";
            return 0;
        }
    }
    
    ProcessInject(pid, path, err);
    if (err != OK) {
        std::cout << GetErrorString(err) << "\nInjection aborted.\n";
        return 2;
    }

    std::cout << "Injected successfully!\n";
    return 0;
}

void StuckCout() {
    std::cout << arg0 << ": Use '"
    <<  arg0 << " --help' for more information.\n";
}