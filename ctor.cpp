#include "ctor.hpp"

constexpr const Cmd cmds[] {
    {"--help", &Help, "Writes relevant information, can be used on options."},
    {"--list", &List, "Lists all processes with matching prefix, expects one argument."},
    {"-l", &List, "Shorthand for --dump"},
    {"--inject", &Inject, "Injects a library into a running process, expects two arguments."},
    {"-i", &Inject, "Shorthand for --inject"}
};

constexpr const int len = sizeof(cmds) / sizeof(cmds[0]);

int main(int argc, char** argv) {

    if (argc < 2) {
        StuckCout(argv[0]);
        return 2;
    }

    for (auto cmd : cmds) {
        if (cmd.name == argv[1]) {
            return cmd.Fn(argc, argv, 1);
        }
    }

    std::cout << argv[0] << ": Unknown command.\n";
    StuckCout(argv[0]);
    return 2;
}

int Help(int argc, char** argv, int argi) {

    std::string_view str(argv[argi - 1]);

    if (str == "./ctor") {
        std::cout
        << "Command: " << argv[0] << " <option> <argument_1> <argument_2> ...\n\n"
        <<
R"(Pick an option from the list below and use --help with them to learn about their arguments.
Note: This tool works best with sudo/administrator permissions.
List of options:

)";
        DumpCmds();
        return 0;
    }

    if (str == "--injector" || str == "-i") {
        std::cout
        << "Command: " << argv[0] << " " << argv[1] << " <prefix> <.so/.dll file path> \n\n"
        <<
R"(Injects a dynamic library file into a running process.
First argument expects the name of the process' executable, or a prefix/substring of it.
Second argument expects the full file path of the dynamic library file to inject.
)";
        return 0;
    }

    if (str == "--list" || str == "-l") {
        std::cout
        << "Command: " << argv[0] << " " << argv[1] << " <prefix>\n\n"
        <<
R"(Lists all processes whom executable's name matches the first argument, or a prefix/substring of it.
)";
        return 0;
    } 

    std::cout << argv[0] << ": No entry.\n";
    return 2;
}

int List(int argc, char** argv, int argi) {

    if (argc < 3) {
        std::cout << argv[0] << ": Expected an argument.\n";
        StuckCout(argv[0]);
        return 2;
    }

    const std::string_view str(argv[argi + 1]);

    if (str == "--help") {
        return Help(argc, argv, argi + 1);
    }

    ProcDumper(argv[argi + 1]);
    return 0;
}

int Inject(int argc, char** argv, int argi) {

    if (argc >= 3 && std::string_view(argv[2]) == "--help") {
        return Help(argc, argv, argi + 1);
    }

    if (argc != 4) {
        std::cout << argv[0] << ": Expected two arguments, but got " << argc - 2 << ".\n";
        StuckCout(argv[0]);
        return 2;
    }

    err_code err;

    //std::cout << "Searching for '" << argv[2] << "'..\n";
    pid_t pid = ProcFinder(argv[2], err);

    if (err != OK) {
        std::cout << GetErrorString(err) << "\n";
        return 2;
    }

    if (!IsDlPathValid(argv[3], err)) {
        std::cout << GetErrorString(err) << "\n";
        return 2;
    }

    std::string proc = GetProcName(pid, err);
    std::string lib_name = GetLibName(argv[3]);

    std::cout << "Process: '" << proc
    << "'\nLibrary: '" << lib_name << "'\n";

    if (GetModuleBase(pid, lib_name.c_str())) {

        std::cout << "Already injected!\n";
        return 0;
    }

    if (true) {
        std::cout << "Continue? [y/n]\n";

        std::string str;
        std::getline(std::cin, str);
        if (str.size() != 1 || std::tolower((unsigned char)str[0]) != 'y')  {
            std::cout << "Aborted.\n";
            return 0;
        }
    }
    
    ProcessInject(pid, argv[3], err);
    if (err != OK) {
        std::cout << GetErrorString(err) << "\n";
        return 2;
    }

    std::cout << "Injected successfully!\n";
    return 0;
}

void DumpCmds(CmdFn single_dump) {
    if (single_dump) {
        for (auto cmd : cmds) {
            if (single_dump == cmd.Fn) {
                std::cout << cmd.name << "       " << cmd.desc << "\n";
                return;
            }

        }
        std::cout << "Unregistered command.\n";
        return;
    }
    
    for (auto cmd : cmds) {
        std::cout << cmd.name << "       " << cmd.desc << "\n";
    }
}

void StuckCout(char* arg0) {
    std::cout << arg0 << ": If you're stuck, use: "
    <<  arg0 << " --help\n";
}