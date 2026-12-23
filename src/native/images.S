.section .rodata
.global archive_start,archive_end
archive_start: .incbin "build/native/initramfs.bin"
archive_end:
.section .note.GNU-stack,"",@progbits
