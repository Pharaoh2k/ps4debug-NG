.intel_syntax noprefix

# __error is now a REAL function (kernel.c) — it forwards to libkernel's __error
# once initKernel() has resolved it, and returns a private fallback slot before
# then.  So it is always safe to call directly here.  (The old libPS4 exposed
# __error as a function-POINTER variable, hence the original `call __error[rip]`;
# that indirection is wrong now and would jump through the first 8 bytes of the
# function's machine code -> garbage control flow.)
.extern __error

.text

.globl syscall
# syscall(n, a, b, c, d, e, f) -- direct: number into rax, arguments shifted down.
# The old form (`xor rax,rax`) went through the indirect SYS_syscall, sysent[0].
# That slot is nosys on 14.05 next to a kstuff-based HEN, so every syscall() returned
# ENOSYS: the installer never reached runinstaller, and in debugger.bin
# loadModule (594) and all sys_proc_*/sys_kern_* calls failed. The seventh C
# argument is on the stack at entry ([rsp+8]).
syscall:
	mov rax, rdi
	mov rdi, rsi
	mov rsi, rdx
	mov rdx, rcx
	mov r10, r8
	mov r8, r9
	mov r9, [rsp+8]
	syscall
	jb _error
	ret

.globl syscall_macro
syscall_macro:
	mov r10, rcx
	syscall
	jb _error
	ret

_error:
	push rax
	call __error
	pop rcx
	mov [rax], ecx
	movq rax, -1
	movq rdx, -1
	ret
