.data
val: .word 42          

.text
main:
    lw   $t0, 0($t1)   # load word at val → $t0 = 42
    addi $t0, $t0, 8   # $t0 = 42 + 8 = 50
    sw   $t0, 4($t1)   # store result at val + 4
