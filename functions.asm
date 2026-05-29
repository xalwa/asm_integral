section .data
    half  dq 0.5
    c2_5  dq 2.5
    c9_5  dq 9.5
    c3    dq 3.0
    c5    dq 5.0

global func1, func2, func3

section .text

; double func1(double x)
; f1(x) = 3 * (0.5 / (x + 1) + 1)
func1:
    push ebp
    mov ebp, esp

    ; stack: 0.5
    fld qword [half]

    ; stack: x, 0.5
    fld qword [ebp + 8]

    ; stack: 1, x, 0.5
    fld1

    ; stack: x + 1, 0.5
    faddp

    ; stack: 0.5 / (x + 1)
    fdivp

    ; stack: 1, 0.5 / (x + 1)
    fld1

    ; stack: 0.5 / (x + 1) + 1
    faddp

    ; stack: 3, 0.5 / (x + 1) + 1
    fld qword [c3]

    ; stack: 3 * (0.5 / (x + 1) + 1)
    fmulp

    mov esp, ebp
    pop ebp
    ret


; double func2(double x)
; f2(x) = 2.5 * x - 9.5
func2:
    push ebp
    mov ebp, esp

    fld qword [ebp + 8]     ; x
    fmul qword [c2_5]       ; 2.5 * x
    fsub qword [c9_5]       ; 2.5 * x - 9.5

    mov esp, ebp
    pop ebp
    ret


; double func3(double x)
; f3(x) = 5 / x
func3:
    push ebp
    mov ebp, esp

    fld qword [c5]          ; 5
    fdiv qword [ebp + 8]    ; 5 / x

    mov esp, ebp
    pop ebp
    ret