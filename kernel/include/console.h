#ifndef FCHICKEN_CONSOLE_H
#define FCHICKEN_CONSOLE_H
struct limine_framebuffer;
void console_init(struct limine_framebuffer *fb);
void console_putc(char c);
#endif
