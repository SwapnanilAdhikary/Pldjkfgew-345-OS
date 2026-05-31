#include "isr.h"
#include "vga.h"
#include "pit.h"
#include "keyboard.h"
#include "mouse.h"
#include <stdint.h>

struct idt_entry {
    uint16_t base_lo;
    uint16_t sel;
    uint8_t  zero;
    uint8_t  flags;
    uint16_t base_hi;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr idtp;
static isr_t irq_handlers[16];

static void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[num].base_lo  = (uint16_t)(base & 0xFFFF);
    idt[num].base_hi  = (uint16_t)((base >> 16) & 0xFFFF);
    idt[num].sel      = sel;
    idt[num].zero     = 0;
    idt[num].flags    = flags;
}

static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline void outb_wait(uint16_t port, uint8_t val) {
    outb(port, val);
    (void)inb(0x80);
}

#define PIC1      0x20      /* master command port */
#define PIC1_DATA 0x21      /* master data port    */
#define PIC2      0xA0      /* slave command port  */
#define PIC2_DATA 0xA1      /* slave data port     */
#define ICW1 0x11           /* init, cascade, expect ICW4 */
#define ICW4 0x01           /* 8086/88 mode */
#define PIC_EOI   0x20      /* non-specific end-of-interrupt */
#define PIC_READ_ISR 0x0B   /* OCW3: next read returns the in-service register */

/* Remap the 8259 PICs so IRQ0..15 land on vectors 0x20..0x2F. ICW1 goes to the
 * command port; ICW2/ICW3/ICW4 and the interrupt mask (OCW1) MUST be written to
 * the data port (command_port + 1). */
static void pic_remap(void) {
    outb_wait(PIC1, ICW1);
    outb_wait(PIC2, ICW1);
    outb_wait(PIC1_DATA, 0x20);     /* ICW2: master vector offset 0x20 */
    outb_wait(PIC2_DATA, 0x28);     /* ICW2: slave vector offset 0x28  */
    outb_wait(PIC1_DATA, 0x04);     /* ICW3: slave is attached to IRQ2 */
    outb_wait(PIC2_DATA, 0x02);     /* ICW3: slave cascade identity    */
    outb_wait(PIC1_DATA, ICW4);
    outb_wait(PIC2_DATA, ICW4);
    outb(PIC1_DATA, 0xFF);          /* mask everything until we unmask */
    outb(PIC2_DATA, 0xFF);
}

static uint8_t pic_read_isr(uint16_t cmd_port) {
    outb(cmd_port, PIC_READ_ISR);
    return inb(cmd_port);
}

void pic_send_eoi(uint8_t irq) {
    /* Spurious IRQ7: the master raised an interrupt that vanished before the
     * acknowledge cycle. Its ISR bit is clear -- send NO EOI, or we corrupt the
     * in-service state and wedge the PIC. */
    if (irq == 7 && !(pic_read_isr(PIC1) & 0x80))
        return;
    /* Spurious IRQ15: ack the master cascade only, never the slave. */
    if (irq == 15 && !(pic_read_isr(PIC2) & 0x80)) {
        outb(PIC1, PIC_EOI);
        return;
    }
    if (irq >= 8) outb(PIC2, PIC_EOI);
    outb(PIC1, PIC_EOI);
}

void irq_install_handler(int irq, isr_t handler) {
    if (irq >= 0 && irq < 16) irq_handlers[irq] = handler;
}

void irq_uninstall_handler(int irq) {
    if (irq >= 0 && irq < 16) irq_handlers[irq] = 0;
}

extern void isr0(void);  extern void isr1(void);  extern void isr2(void);  extern void isr3(void);
extern void isr4(void);  extern void isr5(void);  extern void isr6(void);  extern void isr7(void);
extern void isr8(void);  extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void); extern void isr15(void);
extern void isr16(void); extern void isr17(void); extern void isr18(void); extern void isr19(void);
extern void isr20(void); extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void); extern void isr27(void);
extern void isr28(void); extern void isr29(void); extern void isr30(void); extern void isr31(void);
extern void irq0(void); extern void irq1(void); extern void irq2(void); extern void irq3(void);
extern void irq4(void); extern void irq5(void); extern void irq6(void); extern void irq7(void);
extern void irq8(void); extern void irq9(void); extern void irq10(void); extern void irq11(void);
extern void irq12(void); extern void irq13(void); extern void irq14(void); extern void irq15(void);

static void (*isr_stubs[])(void) = {
    isr0,isr1,isr2,isr3,isr4,isr5,isr6,isr7,isr8,isr9,isr10,isr11,
    isr12,isr13,isr14,isr15,isr16,isr17,isr18,isr19,isr20,isr21,isr22,isr23,
    isr24,isr25,isr26,isr27,isr28,isr29,isr30,isr31
};
static void (*irq_stubs[])(void) = {
    irq0,irq1,irq2,irq3,irq4,irq5,irq6,irq7,
    irq8,irq9,irq10,irq11,irq12,irq13,irq14,irq15
};

void isr_handler(registers_t *r) {
    if (r->int_no < 32) {
        printk("Exception %d at %x\n", r->int_no, r->eip);
        for (;;) __asm__ volatile("hlt");
    }
    uint8_t irq = (uint8_t)(r->int_no - 32);
    if (irq_handlers[irq]) irq_handlers[irq](r);
    if (irq == 0) pit_on_tick();
    if (irq == 1) keyboard_on_irq();
    if (irq == 12) mouse_on_irq();
    pic_send_eoi(irq);
}

void idt_init(void) {
    idtp.limit = (uint16_t)(sizeof(idt) - 1);
    idtp.base  = (uint32_t)&idt;
    for (int i = 0; i < 32; i++)
        idt_set_gate((uint8_t)i, (uint32_t)isr_stubs[i], 0x08, 0x8E);
    for (int i = 0; i < 16; i++)
        idt_set_gate((uint8_t)(32 + i), (uint32_t)irq_stubs[i], 0x08, 0x8E);
    __asm__ volatile("lidt %0" : : "m"(idtp));
    pic_remap();
    outb(PIC1_DATA, 0xF8); /* IRQ0 timer, IRQ1 kbd, IRQ2 cascade */
    outb(PIC2_DATA, 0xEF); /* IRQ12 mouse */
    /* interrupts stay disabled until kernel finishes init */
}

void interrupts_enable(void) {
    __asm__ volatile("sti");
}
