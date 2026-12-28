/* ELF 入口由符号决定；裸二进制从装载地址开始执行，启动段必须排在最前。 */
ENTRY(_start)

SECTIONS
{
    . = 0x87800000;
    .text : {
        KEEP(*(.text._start))
        *(.text*)
    }
    /* 提示字符串随镜像一起载入 DDR，运行地址与加载地址相同。 */
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    /* 启动代码没有清零循环。若引入需要零初始化的静态对象，链接时直接报错。 */
    .bss : { *(.bss*) *(COMMON) }
    ASSERT(SIZEOF(.bss) == 0, "Startup does not initialize .bss")
    ASSERT(. <= 0x89000000, "Image overlaps LCD framebuffer")
}
