/* SPDX-License-Identifier: GPL-2.0-or-later */
ENTRY(keyhook)
SECTIONS {
 . = 0x0800F1A4;
 .text : { KEEP(*(.hook)) KEEP(*(.house)) *(.text*) *(.rodata*) }
 /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment) }
}
