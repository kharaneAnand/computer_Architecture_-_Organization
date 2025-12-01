.data
prompt_n:       .asciiz "Enter the number of elements: "
prompt_array:   .asciiz "\nEnter the elements of the array:\n"
result_msg:     .asciiz "\nSorted Array:\n"
space:          .asciiz " "

.text
.globl main

main:
    # input size of array
    li   $v0, 4
    la   $a0, prompt_n
    syscall

    li   $v0, 5
    syscall
    move $s0, $v0          # store n

    # allocate n*4 bytes on heap
    sll  $a0, $s0, 2
    li   $v0, 9
    syscall
    move $s1, $v0          # array base addr

    # read array elements
    li   $v0, 4
    la   $a0, prompt_array
    syscall

    li   $t0, 0            # loop counter
    move $t1, $s1          # current address
read_loop:
    bge  $t0, $s0, read_loop_end

    li   $v0, 5
    syscall
    sw   $v0, 0($t1)       # arr[i] = input

    addi $t1, $t1, 4
    addi $t0, $t0, 1
    j    read_loop
read_loop_end:

    # call quicksort(arr, 0, n-1)
    move $a0, $s1
    li   $a1, 0
    subi $a2, $s0, 1
    jal  quicksort

    # print sorted array
    li   $v0, 4
    la   $a0, result_msg
    syscall

    move $a0, $s1
    move $a1, $s0
    jal  print_array

    li   $v0, 10           # exit
    syscall

# quicksort(arr, low, high)
quicksort:
    # save registers on stack
    addi $sp, $sp, -20
    sw   $ra, 16($sp)
    sw   $s0, 12($sp)
    sw   $s1, 8($sp)
    sw   $s2, 4($sp)
    sw   $s3, 0($sp)

    move $s0, $a0          # arr base
    move $s1, $a1          # low
    move $s2, $a2          # high

    # base case: if low >= high return
    slt  $t0, $s1, $s2
    beq  $t0, $zero, quicksort_end

    # partition the array, get pivot index
    move $a0, $s0
    move $a1, $s1
    move $a2, $s2
    jal  partition
    move $s3, $v0          # pivot idx

    # quicksort left side
    move $a0, $s0
    move $a1, $s1
    subi $a2, $s3, 1
    jal  quicksort

    # quicksort right side
    move $a0, $s0
    addi $a1, $s3, 1
    move $a2, $s2
    jal  quicksort

quicksort_end:
    # restore registers
    lw   $s3, 0($sp)
    lw   $s2, 4($sp)
    lw   $s1, 8($sp)
    lw   $s0, 12($sp)
    lw   $ra, 16($sp)
    addi $sp, $sp, 20
    jr   $ra

# partition: Lomuto scheme
partition:
    addi $sp, $sp, -12
    sw   $ra, 8($sp)
    sw   $s0, 4($sp)        # pivot
    sw   $s1, 0($sp)        # i index

    # pivot = arr[high]
    sll  $t0, $a2, 2
    addu $t0, $a0, $t0
    lw   $s0, 0($t0)

    subi $s1, $a1, 1        # i = low-1
    move $t1, $a1           # j = low
partition_loop:
    bge  $t1, $a2, partition_loop_end

    # arr[j]
    sll  $t2, $t1, 2
    addu $t2, $a0, $t2
    lw   $t3, 0($t2)

    # if arr[j] <= pivot
    sgt  $t4, $t3, $s0
    bne  $t4, $zero, no_swap

    addi $s1, $s1, 1        # i++
    sll  $t5, $s1, 2
    addu $t5, $a0, $t5
    lw   $t6, 0($t5)

    # swap arr[i], arr[j]
    sw   $t3, 0($t5)
    sw   $t6, 0($t2)

no_swap:
    addi $t1, $t1, 1        # j++
    j    partition_loop
partition_loop_end:

    # place pivot at correct position (i+1)
    addi $t0, $s1, 1
    sll  $t1, $t0, 2
    addu $t1, $a0, $t1
    lw   $t2, 0($t1)

    sll  $t3, $a2, 2
    addu $t3, $a0, $t3

    sw   $s0, 0($t1)
    sw   $t2, 0($t3)

    move $v0, $t0           # return pivot index

    # restore and return
    lw   $s1, 0($sp)
    lw   $s0, 4($sp)
    lw   $ra, 8($sp)
    addi $sp, $sp, 12
    jr   $ra

# print array elements
print_array:
    li   $t0, 0
    move $t1, $a0
print_loop:
    bge  $t0, $a1, print_loop_end

    lw   $a0, 0($t1)        # print arr[i]
    li   $v0, 1
    syscall

    li   $v0, 4             # print space
    la   $a0, space
    syscall

    addi $t1, $t1, 4        # move pointer
    addi $t0, $t0, 1
    j    print_loop
print_loop_end:
    jr   $ra