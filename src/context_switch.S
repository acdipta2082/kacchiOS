/* context_switch.S - Switch the CPU from one process to another
 *
 * C prototype:  void context_switch(PCB* old, PCB* new);
 *
 * Saves the general registers of the running code on its own stack,
 * stores that stack pointer in old->stack_ptr, loads new->stack_ptr and
 * restores the registers saved there. The final "ret" resumes the new
 * process where it last called context_switch().
 *
 * stack_ptr is at offset 8 in the PCB (after pid and state), so the field
 * order in process.h must not change.
 *
 * A brand-new process has no saved context yet, so process_create()
 * builds this frame by hand, starting at stack_ptr:
 *    0-28(%esp)  eight zeroed register slots, consumed by popal
 *   32(%esp)     address of process_trampoline, used by ret
 *   36(%esp)     address of process_exit, reached if the trampoline returns
 */
.section .text
.global context_switch

context_switch:
	/* Nothing to do if there is no new process */
	movl 8(%esp), %eax
	testl %eax, %eax
	je .return

	/* ...or if it has no stack yet */
	cmpl $0, 8(%eax)
	je .return

	/* Save the current registers (8 x 4 bytes) */
	pushal

	/* Store the stack pointer in old->stack_ptr, unless old is NULL.
	 * After pushal, the arguments sit 32 bytes further up the stack. */
	movl 36(%esp), %eax
	testl %eax, %eax
	je .load_new
	movl %esp, 8(%eax)

.load_new:
	/* eax = new */
	movl 40(%esp), %eax

	/* Switch to the new process's stack */
	movl 8(%eax), %esp

	/* Restore its registers and return into it */
	popal
	ret

.return:
	ret

/* Mark the stack as non-executable */
.section .note.GNU-stack,"",@progbits
