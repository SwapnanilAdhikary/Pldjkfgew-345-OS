#ifndef ISR_H
#define ISR_H

#include <stdint.h>

typedef struct {
    uint32_t gs, fs, es, ds;                       /* pushed by isr_common */
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax; /* pusha */
    uint32_t int_no, err_code;                     /* stub */
    uint32_t eip, cs, eflags, useresp, ss;         /* cpu */
} registers_t;

typedef void (*isr_t)(registers_t *);

void idt_init(void);
void interrupts_enable(void);
void irq_install_handler(int irq, isr_t handler);
void irq_uninstall_handler(int irq);

#endif
