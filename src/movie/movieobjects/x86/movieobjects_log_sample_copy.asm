; Type-specific snapshots of log layer times, values, and curve types.
.686p
.xmm
.model flat
option casemap:none

EXTERN Allocate:PROC
EXTERN InsertTimes:PROC
EXTERN InsertCurves:PROC
EXTERN AssignMatrix:PROC
EXTERN FloatValues:PROC
EXTERN FloatSampleTable:DWORD
EXTERN Vector3Values:PROC
EXTERN Vector3SampleTable:DWORD
EXTERN QuaternionValues:PROC
EXTERN QuaternionSampleTable:DWORD
EXTERN BoolValues:PROC
EXTERN BoolSampleTable:DWORD
EXTERN Vector2Values:PROC
EXTERN Vector2SampleTable:DWORD
EXTERN Vector4Values:PROC
EXTERN Vector4SampleTable:DWORD
EXTERN QAngleValues:PROC
EXTERN QAngleSampleTable:DWORD
EXTERN IntValues:PROC
EXTERN IntSampleTable:DWORD
EXTERN ColorValues:PROC
EXTERN ColorSampleTable:DWORD
EXTERN StringValues:PROC
EXTERN StringSampleTable:DWORD
EXTERN TimeValues:PROC
EXTERN TimeSampleTable:DWORD
EXTERN VMatrixValues:PROC
EXTERN VMatrixSampleTable:DWORD

.code

DefineSampleCopy MACRO routine, copy_values, sample_table
    LOCAL branch_df, branch_a5, branch_94, branch_d5, branch_c8
    PUBLIC routine
routine PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 0ch
    push     ebx
    push     40h
    mov      ebx, ecx
    call     Allocate
    xor      edx, edx
    add      esp, 4
    mov      dword ptr [ebp - 8], eax
    cmp      eax, edx
    je       near ptr branch_df
    mov      dword ptr [eax + 4], edx
    mov      dword ptr [eax + 8], edx
    mov      dword ptr [eax + 0ch], edx
    mov      dword ptr [eax + 10h], edx
    mov      dword ptr [eax + 14h], edx
    push     esi
    lea      esi, [eax + 4]
    mov      dword ptr [eax + 18h], edx
    mov      dword ptr [eax + 1ch], edx
    mov      dword ptr [eax + 20h], edx
    mov      dword ptr [eax + 24h], edx
    mov      dword ptr [eax + 28h], edx
    push     edi
    lea      edi, [eax + 18h]
    mov      dword ptr [eax], OFFSET sample_table
    lea      ecx, [eax + 2ch]
    mov      dword ptr [ecx], edx
    mov      dword ptr [ecx + 4], edx
    mov      dword ptr [ecx + 8], edx
    mov      dword ptr [ecx + 0ch], edx
    mov      dword ptr [ecx + 10h], edx
    mov      eax, dword ptr [ebx + 0a4h]
    mov      edx, dword ptr [ebx + 98h]
    push     eax
    push     edx
    call     copy_values
    mov      eax, dword ptr [ebx + 74h]
    mov      ecx, dword ptr [ebx + 68h]
    push     eax
    mov      dword ptr [ebp - 0ch], ecx
    push     0
    mov      ecx, esi
    mov      dword ptr [ebp - 4], eax
    mov      dword ptr [esi + 0ch], 0
    call     InsertTimes
    xor      eax, eax
    cmp      dword ptr [ebp - 4], eax
    jle      short branch_a5
branch_94:
    mov      ecx, dword ptr [ebp - 0ch]
    mov      ecx, dword ptr [ecx + eax*4]
    mov      edx, dword ptr [esi]
    mov      dword ptr [edx + eax*4], ecx
    inc      eax
    cmp      eax, dword ptr [ebp - 4]
    jl       short branch_94
branch_a5:
    mov      esi, dword ptr [ebx + 8ch]
    mov      ebx, dword ptr [ebx + 80h]
    push     esi
    push     0
    mov      ecx, edi
    mov      dword ptr [edi + 0ch], 0
    call     InsertCurves
    xor      eax, eax
    test     esi, esi
    jle      short branch_d5
branch_c8:
    mov      ecx, dword ptr [ebx + eax*4]
    mov      edx, dword ptr [edi]
    mov      dword ptr [edx + eax*4], ecx
    inc      eax
    cmp      eax, esi
    jl       short branch_c8
branch_d5:
    mov      eax, dword ptr [ebp - 8]
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret
branch_df:
    xor      eax, eax
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret
routine ENDP
ENDM

DefineSampleCopy CopyFloatSampleData, FloatValues, FloatSampleTable
DefineSampleCopy CopyVector3SampleData, Vector3Values, Vector3SampleTable
DefineSampleCopy CopyQuaternionSampleData, QuaternionValues, QuaternionSampleTable
DefineSampleCopy CopyBoolSampleData, BoolValues, BoolSampleTable
DefineSampleCopy CopyVector2SampleData, Vector2Values, Vector2SampleTable
DefineSampleCopy CopyVector4SampleData, Vector4Values, Vector4SampleTable
DefineSampleCopy CopyQAngleSampleData, QAngleValues, QAngleSampleTable

DefineWordSampleCopy MACRO routine, copy_values, sample_table
    LOCAL branch_10d, branch_97, branch_86, branch_d0, branch_c0, branch_103, branch_f6
    PUBLIC routine
routine PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 10h
    push     40h
    mov      dword ptr [ebp - 4], ecx
    call     Allocate
    xor      ecx, ecx
    add      esp, 4
    mov      dword ptr [ebp - 0ch], eax
    cmp      eax, ecx
    je       near ptr branch_10d
    mov      edx, dword ptr [ebp - 4]
    mov      dword ptr [eax + 4], ecx
    mov      dword ptr [eax + 8], ecx
    mov      dword ptr [eax + 0ch], ecx
    mov      dword ptr [eax + 10h], ecx
    mov      dword ptr [eax + 14h], ecx
    push     ebx
    push     esi
    mov      dword ptr [eax + 18h], ecx
    mov      dword ptr [eax + 1ch], ecx
    mov      dword ptr [eax + 20h], ecx
    mov      dword ptr [eax + 24h], ecx
    mov      dword ptr [eax + 28h], ecx
    lea      ebx, [eax + 18h]
    lea      esi, [eax + 2ch]
    push     edi
    lea      edi, [eax + 4]
    mov      dword ptr [eax], OFFSET sample_table
    mov      dword ptr [esi], ecx
    mov      dword ptr [esi + 4], ecx
    mov      dword ptr [esi + 8], ecx
    mov      dword ptr [esi + 0ch], ecx
    mov      dword ptr [esi + 10h], ecx
    mov      eax, dword ptr [edx + 0a4h]
    mov      edx, dword ptr [edx + 98h]
    push     eax
    mov      dword ptr [esi + 0ch], ecx
    push     ecx
    mov      ecx, esi
    mov      dword ptr [ebp - 8], eax
    mov      dword ptr [ebp - 10h], edx
    call     copy_values
    xor      eax, eax
    cmp      dword ptr [ebp - 8], eax
    jle      short branch_97
branch_86:
    mov      edx, dword ptr [ebp - 10h]
    mov      edx, dword ptr [edx + eax*4]
    mov      ecx, dword ptr [esi]
    mov      dword ptr [ecx + eax*4], edx
    inc      eax
    cmp      eax, dword ptr [ebp - 8]
    jl       short branch_86
branch_97:
    mov      eax, dword ptr [ebp - 4]
    mov      esi, dword ptr [eax + 74h]
    mov      eax, dword ptr [eax + 68h]
    push     esi
    push     0
    mov      ecx, edi
    mov      dword ptr [ebp - 10h], eax
    mov      dword ptr [edi + 0ch], 0
    call     InsertTimes
    xor      eax, eax
    test     esi, esi
    jle      short branch_d0
    ; Retain the six-byte LEA used for loop alignment.
    db       08dh, 09bh, 0, 0, 0, 0
branch_c0:
    mov      edx, dword ptr [ebp - 10h]
    mov      edx, dword ptr [edx + eax*4]
    mov      ecx, dword ptr [edi]
    mov      dword ptr [ecx + eax*4], edx
    inc      eax
    cmp      eax, esi
    jl       short branch_c0
branch_d0:
    mov      eax, dword ptr [ebp - 4]
    mov      edi, dword ptr [eax + 8ch]
    mov      esi, dword ptr [eax + 80h]
    push     edi
    push     0
    mov      ecx, ebx
    mov      dword ptr [ebx + 0ch], 0
    call     InsertCurves
    xor      eax, eax
    test     edi, edi
    jle      short branch_103
branch_f6:
    mov      edx, dword ptr [esi + eax*4]
    mov      ecx, dword ptr [ebx]
    mov      dword ptr [ecx + eax*4], edx
    inc      eax
    cmp      eax, edi
    jl       short branch_f6
branch_103:
    mov      eax, dword ptr [ebp - 0ch]
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret
branch_10d:
    xor      eax, eax
    mov      esp, ebp
    pop      ebp
    ret
routine ENDP
ENDM

DefineWordSampleCopy CopyIntSampleData, IntValues, IntSampleTable
DefineWordSampleCopy CopyColorSampleData, ColorValues, ColorSampleTable
DefineWordSampleCopy CopyStringSampleData, StringValues, StringSampleTable
DefineWordSampleCopy CopyTimeSampleData, TimeValues, TimeSampleTable

DefineMatrixSampleCopy MACRO routine, copy_values, sample_table
    LOCAL branch_11a, branch_a1, branch_87, branch_d0, branch_c0, branch_111, branch_100
    PUBLIC routine
routine PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 10h
    push     ebx
    push     40h
    mov      dword ptr [ebp - 4], ecx
    call     Allocate
    xor      ebx, ebx
    add      esp, 4
    mov      dword ptr [ebp - 8], eax
    cmp      eax, ebx
    je       near ptr branch_11a
    mov      ecx, dword ptr [ebp - 4]
    mov      dword ptr [eax + 4], ebx
    mov      dword ptr [eax + 8], ebx
    mov      dword ptr [eax + 0ch], ebx
    mov      dword ptr [eax + 10h], ebx
    mov      dword ptr [eax + 14h], ebx
    push     esi
    mov      dword ptr [eax + 18h], ebx
    mov      dword ptr [eax + 1ch], ebx
    mov      dword ptr [eax + 20h], ebx
    mov      dword ptr [eax + 24h], ebx
    mov      dword ptr [eax + 28h], ebx
    lea      esi, [eax + 2ch]
    push     edi
    lea      edi, [eax + 4]
    mov      dword ptr [eax], OFFSET sample_table
    mov      dword ptr [esi], ebx
    mov      dword ptr [esi + 4], ebx
    mov      dword ptr [esi + 8], ebx
    mov      dword ptr [esi + 0ch], ebx
    mov      dword ptr [esi + 10h], ebx
    mov      eax, dword ptr [ecx + 0a4h]
    mov      ecx, dword ptr [ecx + 98h]
    push     eax
    mov      dword ptr [ebp - 10h], ecx
    push     ebx
    mov      ecx, esi
    mov      dword ptr [ebp - 0ch], eax
    mov      dword ptr [esi + 0ch], ebx
    call     copy_values
    cmp      dword ptr [ebp - 0ch], ebx
    jle      short branch_a1
    mov      edx, dword ptr [ebp - 0ch]
    mov      dword ptr [ebp - 0ch], edx
branch_87:
    mov      eax, dword ptr [ebp - 10h]
    lea      ecx, [eax + ebx]
    push     ecx
    mov      ecx, dword ptr [esi]
    add      ecx, ebx
    call     AssignMatrix
    add      ebx, 40h
    dec      dword ptr [ebp - 0ch]
    jne      short branch_87
    xor      ebx, ebx
branch_a1:
    mov      eax, dword ptr [ebp - 4]
    mov      esi, dword ptr [eax + 74h]
    mov      edx, dword ptr [eax + 68h]
    push     esi
    push     ebx
    mov      ecx, edi
    mov      dword ptr [ebp - 10h], edx
    mov      dword ptr [edi + 0ch], ebx
    call     InsertTimes
    xor      eax, eax
    cmp      esi, ebx
    jle      short branch_d0
    nop
branch_c0:
    mov      edx, dword ptr [ebp - 10h]
    mov      edx, dword ptr [edx + eax*4]
    mov      ecx, dword ptr [edi]
    mov      dword ptr [ecx + eax*4], edx
    inc      eax
    cmp      eax, esi
    jl       short branch_c0
branch_d0:
    mov      eax, dword ptr [ebp - 4]
    mov      edi, dword ptr [eax + 8ch]
    mov      eax, dword ptr [eax + 80h]
    mov      esi, dword ptr [ebp - 8]
    push     edi
    push     ebx
    lea      ecx, [esi + 18h]
    mov      dword ptr [ebp - 10h], eax
    mov      dword ptr [esi + 24h], ebx
    call     InsertCurves
    xor      eax, eax
    cmp      edi, ebx
    jle      short branch_111
    jmp      short branch_100
    ; Retain the six-byte LEA used for loop alignment.
    db       08dh, 09bh, 0, 0, 0, 0
branch_100:
    mov      edx, dword ptr [ebp - 10h]
    mov      edx, dword ptr [edx + eax*4]
    mov      ecx, dword ptr [esi + 18h]
    mov      dword ptr [ecx + eax*4], edx
    inc      eax
    cmp      eax, edi
    jl       short branch_100
branch_111:
    pop      edi
    mov      eax, esi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret
branch_11a:
    xor      eax, eax
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret
routine ENDP
ENDM

DefineMatrixSampleCopy CopyVMatrixSampleData, VMatrixValues, VMatrixSampleTable

END
