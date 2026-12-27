ENTRY(_start)
MEMORY { rom : ORIGIN = 0x08000000, LENGTH = 32M
         ewram : ORIGIN = 0x02000000, LENGTH = 256K
         iwram : ORIGIN = 0x03000000, LENGTH = 31K }
SECTIONS {
  .text : { KEEP(*(.header)) *(.text*) *(.rodata*) . = ALIGN(4); } > rom
  .iwram : { __iwram_start = .; *(.iwram*) *(.data*) . = ALIGN(4); __iwram_end = .; } > iwram AT> rom
  __iwram_lma = LOADADDR(.iwram);
  .bss (NOLOAD) : { __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end = .; } > iwram
  .ewram (NOLOAD) : { __ewram_start = .; *(.ewram*) . = ALIGN(4); __ewram_end = .; } > ewram
  ASSERT(__bss_end <= 0x03006E00, "IWRAM piena: lo stack non ci sta")
  /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.comment) }
}
