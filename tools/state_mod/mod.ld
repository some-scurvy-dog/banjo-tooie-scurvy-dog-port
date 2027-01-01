/* As in BKRecompModTemplate, preserve the import and callback section names.
 * The loader assigns the actual addresses when it places this movable mod. */
MEMORY { guest (rwx) : ORIGIN = 0x81000000, LENGTH = 1M }
SECTIONS {
    /DISCARD/ : { *(.got .MIPS.abiflags .reginfo .pdr .comment) }
}
