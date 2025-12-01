.text
.globl main

main:
    addi $s0, $zero, 0       # $s0 = 0 (counter 'i')
    addi $s1, $zero, 5       # $s1 = 5 (end condition)

loop:
    addi $s0, $s0, 1         # i = i + 1
    beq $s0, $s1, done       # if (i == 5), branch to done
    beq $zero, $zero, loop   # Unconditional branch to loop

done:
    sw $s0, 92($zero)        # Store final count (5) at M[92]

halt:
    beq $zero, $zero, halt   # Infinite loop to halt execution