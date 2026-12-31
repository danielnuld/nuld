// Puts the network and TLS libraries where they were in the build that did not freeze (diag.h): the last of our objects.
// Provisional, like that patch. The sizes are for the code as it is: tools/libs_at.py says when they no longer fit.
__asm__(".text\n.space 2872\n.section .rodata\n.space 1712\n.section .bss\n.space 22400\n.text\n");
