#include "ctor.hpp"

const char* arg0;

//optional flags
inline bool skip = false;
inline bool help = false; //shows Help() and exits immediately

constexpr const Bool_Flag b_flags[] = {
{"--help", help},
{"-h", help},
{"-y", skip}
};

constexpr const Enum_Flag e_flags[] = {
{"--list", Op::List},
{"--inject", Op::Inject},
};

inline Op operation = Op::None;

int main(int argc, char** argv) {

    arg0 = argv[0];

    if (argc < 2) {
        Hint();
        return 2;
    }

    const char* prefix = nullptr;
    const char* path   = nullptr;

    int counter = 0;
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-') { //is it not a flag?
            counter++;
            switch (counter) {
                case 1:
                prefix = argv[i];
                continue;

                case 2:
                path = argv[i];
                continue;

                default:
                Log(std::cerr) << "Too many arguments.\n";
                Hint();
                return 2;
            }
        }
        //loops below check bool/enum flags..
        for (auto flag : b_flags) {
            if (flag.name == argv[i]) {
                flag.set = true;
                continue;
            }
        }

        for (auto flag : e_flags) {
            if (flag.name == argv[i]) {
                switch (operation) {

                    case Op::None:
                    operation = flag.op;
                    continue;

                    default:
                    if (operation != flag.op) {
                        Log(std::cerr) << "More than one explicit flag provided.\n";
                        Hint();
                        return 2;
                    }
                }
            }
        }
    }

    switch (operation) { //explicit operations
        case Op::Inject:
        return Inject(prefix, path);

        case Op::List:
        return List(prefix);
    }
    //nothing explicit, what now?
    switch (counter) { //positional operations!

        case 1:
        operation = Op::List;
        return List(prefix);

        case 2:
        operation = Op::Inject;
        return Inject(prefix, path);
    }

    if (help) return Help(); //check help now

    //if you get here you're a genius
    Log(std::cerr) << "Fatal error!\n";
    return 2;
}

int Help(Op operation) {

    switch (operation) {
        case Op::None:
            std::cout
            << "Command: " << arg0 << " <flags> <argument_1> <argument_2>\n\n"
            << R"(Accepts flags and arguments in any order, ignores unrecognized flags.


First given argument expects the name of the process' executable, or a prefix/substring of it.
Second given argument expects the full file path of a dynamic library file to inject.

Passing one argument lists matching processes.
Passing two arguments searches for one process to inject the dynamic library to.

Note: This tool works best with sudo/administrator permissions.
List of flags:

-h, --help            Shows this helpful message, can be used with explicit flags or operations. 
-y                    Skips [y/n] confirmation after resolving all the arguments.

Explicit flags: 

--list                Lists processes.
--inject              Injects a library.
)";
        return 0;

        case Op::List:
            std::cout
            << "Command: " << arg0 << " <prefix>\n\n"
            << R"(Lists all processes whom executable's name matches the first argument, or a prefix/substring of it.
)";
        return 0;

        case Op::Inject:
            std::cout
            << "Command: " << arg0 << " <prefix> <.so/.dll file path> \n\n"
            << R"(Injects a dynamic library file into a running process.
First argument expects the name of the process' executable, or a prefix/substring of it.
Second argument expects the full file path of the dynamic library file to inject.
)";
        return 0;
    }

    Log(std::cerr) << "Oops.. I might need help myself.";
    return 2;
}

int List(const char* prefix) {

    if (help) return Help(operation);

    int counter = ProcDumper(prefix);
    if (counter) Log() << counter << " Processes found.\n";
    else Log(std::cerr) << "Zero processes found.\n";
    return 0;
}

int Inject(const char* prefix, const char* path) {

    if (help) return Help(operation);

    if (!prefix || !path) {
        Log(std::cerr) << "To inject, you must provide 2 arguments.\n";
        return 2;
    }

    err_code err;
    pid_t pid = ProcFinder(prefix, err);

    if (err != OK) {
        Log(std::cerr) << GetErrorString(err) << "\n";
        return 2;
    }

    if (!IsDlPathValid(path, err)) {
        Log(std::cerr) << GetErrorString(err) << "\n";
        return 2;
    }

    std::string proc = GetProcName(pid, err);
    std::string lib_name = GetLibName(path);

    std::cout << "Process: '" << proc
    << "'\nLibrary: '" << lib_name << "'\n";

    if (GetModuleBase(pid, lib_name.c_str())) {

        Log() << "Already injected!\n";
        return 0;
    }

    if (!skip) {
        std::cout << "Continue? [y/n]\n";

        std::string str;
        std::getline(std::cin, str);
        if (str.size() != 1 || std::tolower((unsigned char)str[0]) != 'y')  {
            Log() << "Aborted.\n";
            return 0;
        }
    }
    
    ProcessInject(pid, path, err);
    if (err != OK) {
        Log(std::cerr) << GetErrorString(err) << "\nInjection aborted.\n";
        return 2;
    }

    Log() << "Injected successfully!\n";
    return 0;
}

inline void Hint() {
    Log() << "Use '"
    <<  arg0 << " --help' for more information.\n";
}

 inline std::ostream& Log(std::ostream& out) {
    return out << arg0 << ": ";
}