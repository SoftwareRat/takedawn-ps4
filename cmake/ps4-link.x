/*
 * ps4-link.x - OpenOrbis PS4 linker script with explicit PHDRS for Takedawn.
 *
 * Guarantees:
 *   1. Exactly three non-overlapping PT_LOAD/SCE_RELRO segments in eboot.bin
 *      (R E text, R SCE_RELRO, RW data) — zero duplicate PT_LOAD (no CE-41839-5).
 *   2. .got.plt lives in the WRITABLE RW data segment (after .data.sce_process_param)
 *      with lazy PLT binding (no -z now) so real PS4's ld-elf.so.1 can write
 *      resolved PLT entries without faulting (no CE-34878-0 on first PLT call).
 */
PHDRS
{
	text      PT_LOAD         FLAGS(5); /* R E */
	relro_seg PT_LOAD         FLAGS(6); /* R W -> converted to SCE_RELRO */
	data      PT_LOAD         FLAGS(6); /* R W */
	dynamic   PT_DYNAMIC      FLAGS(6);
	tls       PT_TLS          FLAGS(4);
	eh_frame  PT_GNU_EH_FRAME FLAGS(4);
	relro     PT_GNU_RELRO    FLAGS(4);
}

SECTIONS
{
	.text : ALIGN(0x4000) {
		__text_start = .;
		/* "/libexec/ld-elf.so.1" */
		QUAD(0x6365786562696C2F);
		QUAD(0x2E666C652D646C2F);
		QUAD(0x00000000312E6F73);
		QUAD(0x0000000000000000);
		*(.text .text.*)
	} :text

	.plt : { *(.plt .plt.*) } :text
	.dynsym : { *(.dynsym) } :text
	.gnu.hash : { *(.gnu.hash) } :text
	.hash : { *(.hash) } :text
	.dynstr : { *(.dynstr) } :text
	.rela.dyn : { *(.rela.dyn) } :text
	.rela.plt : { *(.rela.plt) } :text
	.rodata : ALIGN(0x10) { *(.rodata .rodata.*) } :text

	.eh_frame : {
		__eh_frame_start = .;
		KEEP(*(.eh_frame))
		__eh_frame_end = .;
	} :text

	.eh_frame_hdr : {
		__eh_frame_hdr_start = .;
		KEEP(*(.eh_frame_hdr))
		__eh_frame_hdr_end = .;
	} :text :eh_frame

	.data.rel.ro : ALIGN(0x4000) {
		__data_relro_start = .;
		KEEP(*(.data.rel.ro .data.rel.ro.*))
	} :relro_seg :relro

	.init_array : { *(.init_array) } :relro_seg :relro
	.dynamic : { *(.dynamic) } :relro_seg :relro :dynamic
	.tls : { *(.tdata) *(.tbss) } :relro_seg :relro :tls
	.got : ALIGN(8) { *(.got) } :relro_seg :relro

	.data.sce_process_param : ALIGN(0x4000) {
		KEEP(*(.data.sce_process_param))
	} :data

	.data.sce_module_param : ALIGN(0x4000) {
		KEEP(*(.data.sce_module_param))
	} :data

	.got.plt : ALIGN(8) { *(.got.plt) } :data
	.data : { *(.data .data.*) } :data
	.bss : { *(.bss .bss.*) } :data

	/DISCARD/ : {
		QUAD(_GLOBAL_OFFSET_TABLE_)
	}
}
