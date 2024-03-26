/*
** EPITECH PROJECT, 2024
** strace
** File description:
** display_trace
*/

#include "../include/strace.h"
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

void print_syscall(int i, unsigned long *args, long retval, bool option_s)
{
    printf("%s(", table[i].name);
    for (int arg = 0; arg < table[i].nparams; arg++) {
        if (option_s) {
            printf("%ld", args[arg]);
        } else {
            printf("0x%lx", args[arg]);
        }
        if (arg < table[i].nparams - 1)
            printf(", ");
    }
    printf(")\t= ");
    if (option_s) {
        printf("%ld\n", retval);
    } else {
        printf("0x%lx\n", retval);
    }
}

static void display_syscall(pid_t child, bool option_s, t_strace_info *info)
{
    struct user_regs_struct regs;
    unsigned long args[6] = {regs.rdi, regs.rsi
        , regs.rdx, regs.r10, regs.r8, regs.r9};
    long syscall = regs.orig_rax;
    long retval = regs.rax;

    if (ptrace(PTRACE_GETREGS, child, NULL, &regs) == -1) {
        perror("ptrace GETREGS");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; table[i].name != NULL; i++) {
        if (table[i].num == syscall) {
            print_syscall(i, args, retval, option_s);
            break;
        }
    }
}

pid_t get_child_pid(t_strace_info *info)
{
    pid_t child;

    if (info->option_p) {
        child = info->pid;
    } else {
        child = fork();
        if (child == 0) {
            ptrace(PTRACE_TRACEME, 0, NULL, NULL) == -1)
            execvp(info->command, info->argv);
            perror("execvp");
            exit(EXIT_FAILURE);
        }
    }
    return child;
}

void my_trace(t_strace_info *info)
{
    pid_t child = get_child_pid(info);
    int status = 0;
    struct user_regs_struct regs;

    waitpid(child, &status, 0);
    ptrace(PTRACE_SETOPTIONS, child, 0, PTRACE_O_TRACEEXIT);
    while (WIFSTOPPED(status)) {
        ptrace(PTRACE_GETREGS, child, NULL, &regs);
        if (regs.orig_rax != -1)
            display_syscall(child, info->option_s, info);
        ptrace(PTRACE_SINGLESTEP, child, NULL, NULL);
        waitpid(child, &status, 0);
    }
    if (info->option_p)
        ptrace(PTRACE_DETACH, child, NULL, NULL);
    printf("+++ exited with %d +++\n", WEXITSTATUS(status));
}
