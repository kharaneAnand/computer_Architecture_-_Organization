.text
main:
    addi $t0, $zero, 3       # counter = 3
    addi $s0, $zero, 0       # sum = 0

loop:
    beq  $t0, $zero, done    # if t0 == 0 -> exit
    add  $s0, $s0, $t0       # sum += t0
    addi $t0, $t0, -1        # t0--
    j loop
done:

