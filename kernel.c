#include <stdint.h>
#include <stddef.h>

#define VGA_WIDTH	80
#define VGA_HEIGHT	25
#define MB_MAGIC	0x2BADB002

static volatile uint16_t *const vga = (uint16_t *)0xB8000;
static size_t row;
static size_t col;
static uint8_t color = 0x07;	/* light grey on black */

static void term_clear(void)
{
	for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
		vga[i] = (uint16_t)' ' | (uint16_t)color << 8;
	row = 0;
	col = 0;
}

static void term_putc(char c)
{
	if (c == '\n') {
		col = 0;
		if (++row == VGA_HEIGHT)
			row = 0;
		return;
	}
	vga[row * VGA_WIDTH + col] = (uint16_t)c | (uint16_t)color << 8;
	if (++col == VGA_WIDTH) {
		col = 0;
		if (++row == VGA_HEIGHT)
			row = 0;
	}
}

static void term_write(const char *s)
{
	while (*s)
		term_putc(*s++);
}

void kernel_main(uint32_t magic, uint32_t mb_info)
{
	(void)mb_info;	/* memory map lives here, use later */
	term_clear();
	if (magic != MB_MAGIC) {
		color = 0x4F;	/* white on red */
		term_write("Not booted by a Multiboot loader!\n");
		return;
	}
	term_write("hello world\n");
}
