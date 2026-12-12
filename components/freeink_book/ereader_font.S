/* Embed the pinned reader font as flash-mapped, read-only data. */
.section .rodata.ereader_font,"a"
.balign 4
.global sticky_ereader_font_start
.global sticky_ereader_font_end
sticky_ereader_font_start:
.incbin STICKY_EREADER_FONT_FILE
sticky_ereader_font_end:
