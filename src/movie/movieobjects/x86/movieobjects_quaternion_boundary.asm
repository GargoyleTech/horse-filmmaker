; Advance a quaternion boundary by a fixed rotation per time step, then
; interpolate to the requested tick and return through the cdecl result slot.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE

QuaternionInvert TEXTEQU <?QuaternionInvert@@YAXABVQuaternion@@AAV1@@Z>
QuaternionMult TEXTEQU <?QuaternionMult@@YAXABVQuaternion@@0AAV1@@Z>
QuaternionSlerp TEXTEQU <?QuaternionSlerp@@YAXABVQuaternion@@0MAAV1@@Z>
QuaternionNormalize TEXTEQU <?QuaternionNormalize@@YAMAAVQuaternion@@@Z>
GetFractionOfTimeBetween TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
EXTERN QuaternionInvert:NEAR
EXTERN QuaternionMult:NEAR
EXTERN QuaternionSlerp:NEAR
EXTERN QuaternionNormalize:NEAR
EXTERN GetFractionOfTimeBetween:NEAR

; First stack argument is the hidden return pointer, followed by three
; by-value quaternions and four DmeTime_t values.
ARG_RESULT EQU 8
ARG_INITIAL EQU 0ch
ARG_REFERENCE_START EQU 1ch
ARG_REFERENCE_END EQU 2ch
ARG_INITIAL_TIME EQU 3ch
ARG_REFERENCE_START_TIME EQU 40h
ARG_REFERENCE_END_TIME EQU 44h
ARG_TARGET_TIME EQU 48h

INVERTED_REFERENCE EQU -34h
ROTATION_STEP EQU -24h
ROTATION_ACCUMULATED EQU -14h
FRACTION EQU -4

.code
PUBLIC quat_boundary_step
quat_boundary_step PROC
    push ebp
    mov ebp, esp
    sub esp, 34h
    push edi

    ; Compute the delta quaternion from the two reference orientations.
    lea eax, [ebp + INVERTED_REFERENCE]
    push eax
    lea ecx, [ebp + ARG_REFERENCE_START]
    push ecx
    call QuaternionInvert
    lea edx, [ebp + ROTATION_STEP]
    push edx
    lea eax, [ebp + INVERTED_REFERENCE]
    push eax
    lea ecx, [ebp + ARG_REFERENCE_END]
    push ecx
    call QuaternionMult

    mov edi, dword ptr [ebp + ARG_REFERENCE_END_TIME]
    add esp, 14h
    sub edi, dword ptr [ebp + ARG_REFERENCE_START_TIME]
    je near ptr return_initial
    mov eax, dword ptr [ebp + ARG_TARGET_TIME]
    mov ecx, dword ptr [ebp + ARG_INITIAL_TIME]
    cmp eax, ecx
    je near ptr return_initial

    ; Begin accumulation at the initial orientation and time.
    movq xmm0, qword ptr [ebp + ARG_INITIAL]
    movq qword ptr [ebp + ROTATION_ACCUMULATED], xmm0
    movq xmm0, qword ptr [ebp + ARG_INITIAL + 8]
    push esi
    movq qword ptr [ebp + ROTATION_ACCUMULATED + 8], xmm0
    mov esi, ecx
    jle short check_backward
    jmp short advance_forward
    ALIGN 16

advance_forward:
    lea edx, [ebp + ROTATION_ACCUMULATED]
    push edx
    mov eax, edx
    push eax
    lea ecx, [ebp + ROTATION_STEP]
    push ecx
    call QuaternionMult
    mov eax, dword ptr [ebp + ARG_TARGET_TIME]
    add esi, edi
    add esp, 0ch
    cmp esi, eax
    jl short advance_forward
    jmp short reload_initial_time

check_backward:
    cmp ecx, eax
    jle short interpolate_boundary

advance_backward:
    lea edx, [ebp + ROTATION_ACCUMULATED]
    push edx
    mov eax, edx
    push eax
    lea ecx, [ebp + ROTATION_STEP]
    push ecx
    call QuaternionMult
    mov eax, dword ptr [ebp + ARG_TARGET_TIME]
    add esi, edi
    add esp, 0ch
    cmp esi, eax
    jg short advance_backward

reload_initial_time:
    mov ecx, dword ptr [ebp + ARG_INITIAL_TIME]

interpolate_boundary:
    ; Fraction(target, initial, accumulated, false) is returned in st(0).
    push 0
    push esi
    push ecx
    push eax
    call GetFractionOfTimeBetween
    fstp dword ptr [ebp + FRACTION]
    mov esi, dword ptr [ebp + ARG_RESULT]
    movss xmm0, dword ptr [ebp + FRACTION]
    add esp, 10h
    push esi
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [ebp + ROTATION_ACCUMULATED]
    push edx
    lea eax, [ebp + ARG_INITIAL]
    push eax
    call QuaternionSlerp
    push esi
    call QuaternionNormalize
    fstp st(0)
    add esp, 14h
    mov eax, esi
    pop esi
    pop edi
    mov esp, ebp
    pop ebp
    ret

return_initial:
    mov eax, dword ptr [ebp + ARG_RESULT]
    movq xmm0, qword ptr [ebp + ARG_INITIAL]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp + ARG_INITIAL + 8]
    movq qword ptr [eax + 8], xmm0
    pop edi
    mov esp, ebp
    pop ebp
    ret
quat_boundary_step ENDP
END
