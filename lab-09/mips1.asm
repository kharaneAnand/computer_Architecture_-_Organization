.text
.globl main

main:
    addi $t0, $zero, 20      # $t0 = 20
    addi $t1, $zero, 7       # $t1 = 7
    sub  $t2, $t0, $t1       # $t2 = $t0 - $t1 = 13
    
    sw   $t2, 52($zero)      # Store result 13 at M[52]
    lw   $s1, 52($zero)      # Load value from M[52] into $s1

halt:
    beq $zero, $zero, halt   # Infinite loop to halt execution