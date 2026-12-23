; ReplaceKeys overloads exposed by the typed CDme log-layer wrappers.
.686p
.model flat
option casemap:none

EXTERN SetTimes:PROC
EXTERN RemoveTimes:PROC
EXTERN InsertTimes:PROC

EXTERN FloatSet:PROC
EXTERN FloatRemove:PROC
EXTERN FloatInsert:PROC
EXTERN Vector3Set:PROC
EXTERN Vector3Remove:PROC
EXTERN Vector3Insert:PROC
EXTERN QuaternionSet:PROC
EXTERN QuaternionRemove:PROC
EXTERN QuaternionInsert:PROC
EXTERN BoolSet:PROC
EXTERN BoolRemove:PROC
EXTERN BoolInsert:PROC
EXTERN IntSet:PROC
EXTERN IntRemove:PROC
EXTERN IntInsert:PROC
EXTERN ColorSet:PROC
EXTERN ColorRemove:PROC
EXTERN ColorInsert:PROC
EXTERN VMatrixSet:PROC
EXTERN VMatrixRemove:PROC
EXTERN VMatrixInsert:PROC
EXTERN Vector2Set:PROC
EXTERN Vector2Remove:PROC
EXTERN Vector2Insert:PROC
EXTERN Vector4Set:PROC
EXTERN Vector4Remove:PROC
EXTERN Vector4Insert:PROC
EXTERN QAngleSet:PROC
EXTERN QAngleRemove:PROC
EXTERN QAngleInsert:PROC
EXTERN StringSet:PROC
EXTERN StringRemove:PROC
EXTERN StringInsert:PROC

.code

DefineReplaceKeys MACRO routine, set_values, remove_values, insert_values_fn
    LOCAL finish, prepare_update, replace_times, advance_key, finish_scan, scan_key, insert_times, replace_values, insert_values
    PUBLIC routine
routine PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 14h
    mov      eax, dword ptr [ebp + 0ch]
    push     ebx
    push     esi
    push     edi
    mov      edi, dword ptr [ebp + 8]
    mov      esi, dword ptr [edi + 0ch]
    mov      ebx, ecx
    mov      dword ptr [ebp - 4], ebx
    cmp      esi, dword ptr [eax + 0ch]
    jne      near ptr finish
    mov      edx, dword ptr [ebx]
    test     esi, esi
    jne      short prepare_update
    mov      eax, dword ptr [edx + 90h]
    call     eax
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
prepare_update:
    mov      eax, dword ptr [edx + 0cch]
    call     eax
    mov      edx, dword ptr [edi]
    mov      ecx, dword ptr [edx]
    mov      eax, dword ptr [edx + esi*4 - 4]
    mov      dword ptr [ebp - 10h], ecx
    mov      ecx, dword ptr [ebx + 74h]
    mov      dword ptr [ebp - 14h], eax
    xor      edi, edi
    xor      eax, eax
    mov      dword ptr [ebp - 0ch], edx
    lea      esi, [ecx - 1]
    test     ecx, ecx
    jle      short replace_times
    mov      ebx, dword ptr [ebx + 68h]
    mov      dword ptr [ebp - 8], ebx
scan_key:
    mov      edx, dword ptr [ebx]
    cmp      edx, dword ptr [ebp - 10h]
    jl       short advance_key
    cmp      edx, dword ptr [ebp - 14h]
    jg       short finish_scan
    cmp      edi, -1
    cmove    edi, eax
    mov      esi, eax
advance_key:
    mov      ebx, dword ptr [ebp - 8]
    inc      eax
    add      ebx, 4
    mov      dword ptr [ebp - 8], ebx
    cmp      eax, ecx
    jl       short scan_key
finish_scan:
    mov      edx, dword ptr [ebp - 0ch]
replace_times:
    mov      ecx, dword ptr [ebp + 8]
    mov      ebx, dword ptr [ecx + 0ch]
    mov      ecx, dword ptr [ebp - 4]
    sub      esi, edi
    inc      esi
    add      ecx, 68h
    cmp      esi, ebx
    jl       short insert_times
    push     edx
    push     ebx
    push     edi
    call     SetTimes
    mov      ecx, dword ptr [ebp - 4]
    mov      edx, esi
    sub      edx, ebx
    push     edx
    add      ebx, edi
    push     ebx
    add      ecx, 68h
    call     RemoveTimes
    jmp      short replace_values
insert_times:
    mov      eax, ebx
    sub      eax, esi
    push     eax
    lea      edx, [edi + esi]
    push     edx
    call     InsertTimes
    mov      eax, dword ptr [ebp - 0ch]
    mov      ecx, dword ptr [ebp - 4]
    push     eax
    push     ebx
    push     edi
    add      ecx, 68h
    call     SetTimes
replace_values:
    mov      eax, dword ptr [ebp + 0ch]
    mov      ebx, dword ptr [eax + 0ch]
    mov      ecx, dword ptr [ebp - 4]
    mov      eax, dword ptr [eax]
    add      ecx, 98h
    mov      dword ptr [ebp + 0ch], eax
    mov      dword ptr [ebp + 8], ecx
    cmp      esi, ebx
    jl       short insert_values
    push     eax
    push     ebx
    push     edi
    call     set_values
    mov      ecx, dword ptr [ebp + 8]
    sub      esi, ebx
    push     esi
    add      ebx, edi
    push     ebx
    call     remove_values
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
insert_values:
    mov      edx, ebx
    sub      edx, esi
    push     edx
    add      esi, edi
    push     esi
    call     insert_values_fn
    mov      eax, dword ptr [ebp + 0ch]
    mov      ecx, dword ptr [ebp + 8]
    push     eax
    push     ebx
    push     edi
    call     set_values
finish:
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
routine ENDP
ENDM

DefineReplaceKeys ReplaceFloatKeys, FloatSet, FloatRemove, FloatInsert
DefineReplaceKeys ReplaceVector3Keys, Vector3Set, Vector3Remove, Vector3Insert
DefineReplaceKeys ReplaceQuaternionKeys, QuaternionSet, QuaternionRemove, QuaternionInsert
DefineReplaceKeys ReplaceBoolKeys, BoolSet, BoolRemove, BoolInsert
DefineReplaceKeys ReplaceIntKeys, IntSet, IntRemove, IntInsert
DefineReplaceKeys ReplaceColorKeys, ColorSet, ColorRemove, ColorInsert
DefineReplaceKeys ReplaceVMatrixKeys, VMatrixSet, VMatrixRemove, VMatrixInsert
DefineReplaceKeys ReplaceVector2Keys, Vector2Set, Vector2Remove, Vector2Insert
DefineReplaceKeys ReplaceVector4Keys, Vector4Set, Vector4Remove, Vector4Insert
DefineReplaceKeys ReplaceQAngleKeys, QAngleSet, QAngleRemove, QAngleInsert
DefineReplaceKeys ReplaceStringKeys, StringSet, StringRemove, StringInsert
DefineReplaceKeys ReplaceTimeKeys, SetTimes, RemoveTimes, InsertTimes

END
