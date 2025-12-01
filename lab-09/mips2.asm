.text
.globl main

main:
    addi $t0, $zero, 25      # $t0 = 25 (A)
    addi $t1, $zero, 18      # $t1 = 18 (B)
    
    slt $t2, $t0, $t1        # $t2 = (A < B) ? 1 : 0.  $t2 will be 0.
    
    beq $t2, $zero, A_is_max # if $t2 == 0 (A >= B), branch
    
    # B is max (not taken in this case)
    sw $t1, 80($zero)        # Store B at M[80]
    beq $zero, $zero, halt   # Jump to halt

A_is_max:
    # A is max (taken in this case)
    sw $t0, 80($zero)        # Store A at M[80]

halt:
    beq $zero, $zero, halt   # Infinite loop to halt execution