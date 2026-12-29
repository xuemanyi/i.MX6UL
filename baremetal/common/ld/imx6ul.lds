#if STARTUP_STAGE != 4 && STARTUP_STAGE != 5 && STARTUP_STAGE != 9
#error Invalid STARTUP_STAGE
#endif

/* 05 起显式指定入口并匹配子段，公共脚本沿用该规则。 */
ENTRY(_start)

SECTIONS
{
	/* 04 引入，所有实验共用相同的 DDR 起始地址。 */
	. = 0x87800000;

	.text :
	{
#if STARTUP_STAGE == 4
		/* 04 按整个对象匹配输入段，保留原镜像布局和符号地址。 */
		start.o
		main.o
#endif
		KEEP(*(.text._start))
		*(.text)
		*(.text.*)
	}

	.rodata ALIGN(4) :
	{
		*(.rodata)
		*(.rodata.*)
	}

	.data ALIGN(4) :
	{
		*(.data)
		*(.data.*)
	}

	/* 05 起在 BSS 两端显式对齐，04～08 使用边界符号清零。 */
	. = ALIGN(4);
	__bss_start = .;

	.bss ALIGN(4) :
	{
		*(.bss)
		*(.bss.*)
		*(COMMON)
	}

	. = ALIGN(4);
	__bss_end = .;
}
