/* context_switch.S - Switch from one process to another
 *
 * void context_switch(PCB* old, PCB* new);
 *
 * Saves old's registers on its stack, then loads new's stack and
 * registers. stack_ptr is at offset 8 in the PCB.
 */
.section .text
.global context_switch

context_switch:
	/* No new process: return */
	movl 8(%esp), %eax
	testl %eax, %eax
	je .return

	/* New process has no stack: return */
	cmpl $0, 8(%eax)
	je .return

	/* Save registers */
	pushal

	/* Save stack pointer in old->stack_ptr (if old is not NULL) */
	movl 36(%esp), %eax
	testl %eax, %eax
	je .load_new
	movl %esp, 8(%eax)

.load_new:
	/* eax = new */
	movl 40(%esp), %eax

	/* Load the new stack */
	movl 8(%eax), %esp

	/* Restore registers and jump into the new process */
	popal
	ret

.return:
	ret

/* Non-executable stack */
.section .note.GNU-stack,"",@progbits
