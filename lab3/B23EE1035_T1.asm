        .data
Numerator:    .asciiz "Enter The  numerator (N): "
Denominator:    .asciiz "Enter The  denominator (D): "
result:  .asciiz "Reduced fraction is : "
slash:      .asciiz "/"
newline:    .asciiz "\n"

        .text
        .globl main

main:
       
        li      $v0, 4               
        la      $a0, Numerator
        syscall

        li      $v0, 5              
        syscall
        move    $t0, $v0           

     
        li      $v0, 4
        la      $a0, Denominator
        syscall

        li      $v0, 5
        syscall
        move    $t1, $v0             

      
        move    $a0, $t0           
        move    $a1, $t1           
        jal     gcd
        move    $t2, $v0             

       
        div     $t0, $t2             
        mflo    $t3                  

        div     $t1, $t2             
        mflo    $t4                  

        # Printing the  result
        li      $v0, 4
        la      $a0, result
        syscall

        li      $v0, 1               
        move    $a0, $t3
        syscall

        li      $v0, 4               
        la      $a0, slash
        syscall

        li      $v0, 1             
        move    $a0, $t4
        syscall

        li      $v0, 4              
        la      $a0, newline
        syscall

        # Exit program
        li      $v0, 10
        syscall

gcd:
        beq     $a1, $zero, gcd_done 

      
        addi    $sp, $sp, -8
        sw      $ra, 4($sp)
        sw      $a0, 0($sp)          

        # computing the  remainder: a0 % a1
        div     $a0, $a1
        mfhi    $t5                 

        move    $a0, $a1             
        move    $a1, $t5              
        jal     gcd                  

        # restore ra
        lw      $ra, 4($sp)
        addi    $sp, $sp, 8
        jr      $ra

gcd_done:
        move    $v0, $a0            
        jr      $ra
