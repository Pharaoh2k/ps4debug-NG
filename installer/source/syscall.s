.intel_syntax noprefix

.extern __error

.text

# syscall(n, a, b, c, d, e, f) -- direct: number into rax, arguments shifted down.
# The old form (`xor rax,rax`) went through the indirect SYS_syscall, sysent[0].
# That slot is nosys on 14.05 next to a kstuff-based HEN, so every syscall() returned
# ENOSYS: the installer never reached runinstaller, and in debugger.bin
# loadModule (594) and all sys_proc_*/sys_kern_* calls failed. The seventh C
# argument is on the stack at entry ([rsp+8]).
.globl syscall
syscall:
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    mov rdx, rcx
    mov r10, r8
    mov r8, r9
    mov r9, [rsp+8]
    syscall
    ret

# The SYSCALL(name, number) macros set rax themselves and jump here.
.globl syscall_macro
syscall_macro:
    mov r10, rcx
    syscall
    ret
