#include "injection.hpp"

inline void ProcessAttach(pid_t pid, err_code &err)
{

    if (ptrace(PTRACE_ATTACH, pid, 0, 0))
    {
        err = PROC_ATTACH_FAIL;
        return;
    }

    int status;
    for (int i = 0; i < 10; i++)
    {
        if (waitpid(pid, &status, 0) <= 0)
            break;
        if (!WIFSTOPPED(status))
            break;

        int sig = WSTOPSIG(status);

        if (sig == SIGSTOP)
            return;

        ptrace(PTRACE_CONT, pid, 0, sig);
    }

    err = PROC_ATTACH_FAIL;
    ProcessDetach(pid);
}

void ProcessInject(pid_t pid, const char *module, err_code &err)
{ // must call after ProcAttach

    if (!module)
    {
        err = FILE_NOT_EXIST;
        return;
    }

    ProcessAttach(pid, err);
    if (err)
        return;

    // get traced dlopen va ptr
    Dl_info info{};
    if (!dladdr(reinterpret_cast<const void *>(dlopen), &info)) {
        std::cout << 1;
        err = RESOLVE_FAIL;
        return;
    }
    uintptr_t dlopen_rva = (uintptr_t)info.dli_saddr - (uintptr_t)info.dli_fbase;
    uintptr_t dlopen_base = GetModuleBase(pid, "libc.so", &err);
    if (err) {
        std::cout << 3;
        return;
    }

    uintptr_t dlopen_ptr = dlopen_base + dlopen_rva;

#ifdef debug
    std::cout << "dlopen() addr: 0x" << (void *)dlopen << "\n";
    std::cout << info.dli_fbase << ": " << info.dli_fname << "\n";
    std::cout << info.dli_saddr << ": " << info.dli_sname << "\n";
    std::cout << "rva: 0x" << dlopen_rva << "\n";
#endif

    user_regs_struct orig_regs, mod_regs;

    if (ptrace(PTRACE_GETREGS, pid, 0, &orig_regs))
    {
        std::cout << 2;
        err = RESOLVE_FAIL;
        return;
    }

    mod_regs = orig_regs;

    // call rax; int3 (sigtrap); nop; nop; nop.. must be 8 byte aligned cuz ABI
    alignas(long) uint8_t code[8] = {0xff, 0xd0, 0xcc, 0x90, 0x90, 0x90, 0x90, 0x90};
    long orig_code = ptrace(PTRACE_PEEKTEXT, pid, orig_regs.rip, 0); // saves og bytes
    ptrace(PTRACE_POKETEXT, pid, orig_regs.rip, *(long *)code);      // swaps, expects a long type value hence deref

    // align the stack and poke path
    size_t len = std::strlen(module) + 1;
    size_t aligned_len = ((len >> 4) + 1) << 4;
    mod_regs.rsp = (mod_regs.rsp & ~0xFULL) - 128 - aligned_len;

    size_t tail = len % 8;
    long word = 0;
    for (int i = 0; i * sizeof(long) < len - tail; i++)
    { // lowk byte-aligned memcpy to prevent asm level sigsegv

        std::memcpy(&word, module + i * sizeof(long), sizeof(long));
        ptrace(PTRACE_POKETEXT, pid, mod_regs.rsp + i * sizeof(long), word);
    }
    // word = 0;
    std::memcpy(&word, module + (len - tail), tail);
    ptrace(PTRACE_POKETEXT, pid, mod_regs.rsp + (len - tail), word);

    // modify regs
    mod_regs.rdi = mod_regs.rsp;
    mod_regs.rsi = RTLD_LAZY;
    mod_regs.rax = dlopen_ptr;
    mod_regs.orig_rax = -1;

    ptrace(PTRACE_SETREGS, pid, 0, &mod_regs);
    ptrace(PTRACE_CONT, pid, 0, 0);

    int status;
    bool injected = false;
    for (int i = 0; i < 10; i++)
    {
        if (waitpid(pid, &status, 0) <= 0 || !WIFSTOPPED(status))
        {
            err = PROC_INJECT_FAIL;
            goto cleanup;
        }
        int sig = WSTOPSIG(status);

        if (sig == SIGSEGV || sig == SIGABRT)
        {
            err = PROC_INJECT_FAIL;
            goto cleanup;
        }

        ptrace(PTRACE_GETREGS, pid, 0, &mod_regs);
        if (orig_regs.rip + 3 == mod_regs.rip)
        {
            injected = true;
            break;
        }
        std::cout << orig_regs.rip + 3 << " " << mod_regs.rip << "\n";
        ptrace(PTRACE_CONT, pid, 0, sig);
    }

    if (!injected || mod_regs.rax == 0)
        err = PROC_INJECT_FAIL;

cleanup:
    ptrace(PTRACE_POKETEXT, pid, orig_regs.rip, orig_code);
    ptrace(PTRACE_SETREGS, pid, 0, &orig_regs);
    ProcessDetach(pid);
}

inline void ProcessDetach(pid_t pid)
{
    ptrace(PTRACE_DETACH, pid, 0, 0);
}