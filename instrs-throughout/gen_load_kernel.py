#!/usr/bin/env python3

N_UNROLL = 458
BYTE_PER_INT = 4
filename = "kernel_458.S"

with open(filename, "w") as f:
    f.write("    .text\n")
    f.write("    .p2align 6\n")
    f.write("    .globl kernel_458\n")
    f.write("    .type  kernel_458, @function\n")
    f.write("kernel_458:\n")
    f.write("    test   %rcx, %rcx\n")  
    f.write("    jz     .Ldone\n\n")

    f.write(".Lloop:\n")

    # rdi = a, rsi = b, rdx = c, rcx = blocks
    for i in range(N_UNROLL):
        offset = i * BYTE_PER_INT

        f.write(f"    mov    {offset}(%rdi), %eax\n")
        f.write(f"    mov    {offset}(%rsi), %ebx\n")
        f.write(f"    mov    {offset}(%rdx), %r8d\n")
        # store
        #f.write(f"    mov    %eax, {offset}(%rdx)\n")

    total_advance = N_UNROLL * BYTE_PER_INT
    f.write(f"\n    add    ${total_advance}, %rdi\n")
    f.write(f"    add    ${total_advance}, %rsi\n")
    f.write(f"    add    ${total_advance}, %rdx\n\n")

    f.write("    dec    %rcx\n")
    f.write("    jnz    .Lloop\n\n")

    f.write(".Ldone:\n")
    f.write("    ret\n")
    f.write("    .size  kernel_458, .-kernel_458\n")
    f.write("    .section .note.GNU-stack,\"\",@progbits\n")

print(f"Generated {filename} with unroll={N_UNROLL}.")

