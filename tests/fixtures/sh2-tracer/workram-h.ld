ENTRY(_start)

MEMORY
{
    WRAMH (rwx) : ORIGIN = 0x06004000, LENGTH = 0x00010000
}

SECTIONS
{
    . = ORIGIN(WRAMH);
    __image_start = .;
    .text :
    {
        KEEP(*(.text))
        KEEP(*(.text.*))
    } > WRAMH
    .rodata :
    {
        *(.rodata*)
    } > WRAMH
    . = ALIGN(2);
    __image_end = .;

    __result_base = 0x06020000;
    __result_end = 0x06020044;
    __stack_base = 0x060F0000;
    __stack_top = 0x06100000;

    ASSERT(_start == ORIGIN(WRAMH), "entry must be at the selected image base")
    ASSERT(__image_end - __image_start <= 65536, "image exceeds the direct-load software cap")
    ASSERT(__image_end <= ORIGIN(WRAMH) + LENGTH(WRAMH), "image exceeds the selected image region")
    ASSERT(__image_end <= __stack_base, "image overlaps the reserved software stack")
    ASSERT(__result_base >= 0x06000000, "result words precede direct-load WorkRAM-H")
    ASSERT(__result_end <= 0x06100000, "result words exceed direct-load WorkRAM-H")
    ASSERT(__result_end > __result_base, "result words have an empty range")
    ASSERT(__stack_top - __stack_base == 65536, "stack reservation must remain 64 KiB")
}
