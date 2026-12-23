; Restores a typed log-layer sample snapshot.
.686p
.model flat
option casemap:none

EXTERN SwapTimes:PROC
EXTERN SwapCurves:PROC
EXTERN CopyTimes:PROC
EXTERN CopyCurves:PROC
EXTERN SwapFloatValues:PROC
EXTERN CopyFloatValues:PROC
EXTERN SwapVector3Values:PROC
EXTERN CopyVector3Values:PROC
EXTERN SwapQuaternionValues:PROC
EXTERN CopyQuaternionValues:PROC
EXTERN SwapBoolValues:PROC
EXTERN CopyBoolValues:PROC
EXTERN SwapIntValues:PROC
EXTERN CopyIntValues:PROC
EXTERN SwapColorValues:PROC
EXTERN CopyColorValues:PROC
EXTERN SwapVMatrixValues:PROC
EXTERN CopyVMatrixValues:PROC
EXTERN SwapVector2Values:PROC
EXTERN CopyVector2Values:PROC
EXTERN SwapVector4Values:PROC
EXTERN CopyVector4Values:PROC
EXTERN SwapQAngleValues:PROC
EXTERN CopyQAngleValues:PROC
EXTERN SwapStringValues:PROC
EXTERN CopyStringValues:PROC
EXTERN SwapTimeValues:PROC
EXTERN CopyTimeValues:PROC

.code

DefineRestore MACRO routine, type_code, swap_values, copy_values, use_index
    LOCAL finish, copy_snapshot, disown_snapshot, clear_handle
    PUBLIC routine
routine PROC
    push     ebp
    mov      ebp, esp
    push     ebx
    mov      ebx, dword ptr [ebp + 8]
    push     edi
    mov      edi, ecx
    mov      ecx, dword ptr [ebx]
    test     ecx, ecx
    je       near ptr finish
    mov      eax, dword ptr [ecx]
    mov      edx, dword ptr [eax + 4]
    call     edx
    cmp      eax, type_code
    jne      near ptr finish
    cmp      byte ptr [ebp + 0ch], 0
    push     esi
    mov      esi, dword ptr [ebx]
    je       short copy_snapshot
    lea      eax, [esi + 2ch]
    push     eax
    lea      ecx, [edi + 98h]
    call     swap_values
    lea      eax, [esi + 4]
    push     eax
    lea      ecx, [edi + 68h]
    call     SwapTimes
    IF use_index
        add      esi, 18h
        push     esi
    ELSE
        lea      eax, [esi + 18h]
        push     eax
    ENDIF
    lea      ecx, [edi + 80h]
    call     SwapCurves
    jmp      short disown_snapshot
copy_snapshot:
    mov      eax, dword ptr [esi + 38h]
    mov      ecx, dword ptr [esi + 2ch]
    push     eax
    push     ecx
    lea      ecx, [edi + 98h]
    call     copy_values
    mov      edx, dword ptr [esi + 10h]
    mov      eax, dword ptr [esi + 4]
    push     edx
    push     eax
    lea      ecx, [edi + 68h]
    call     CopyTimes
    mov      ecx, dword ptr [esi + 24h]
    mov      edx, dword ptr [esi + 18h]
    push     ecx
    push     edx
    lea      ecx, [edi + 80h]
    call     CopyCurves
disown_snapshot:
    mov      ecx, dword ptr [ebx]
    pop      esi
    test     ecx, ecx
    je       short clear_handle
    mov      eax, dword ptr [ecx]
    mov      edx, dword ptr [eax]
    push     1
    call     edx
clear_handle:
    mov      dword ptr [ebx], 0
finish:
    pop      edi
    pop      ebx
    pop      ebp
    ret      8
routine ENDP
ENDM

DefineRestore RestoreFloatSampleData, 3, SwapFloatValues, CopyFloatValues, 0
DefineRestore RestoreVector3SampleData, 10, SwapVector3Values, CopyVector3Values, 1
DefineRestore RestoreQuaternionSampleData, 13, SwapQuaternionValues, CopyQuaternionValues, 0
DefineRestore RestoreBoolSampleData, 4, SwapBoolValues, CopyBoolValues, 0
DefineRestore RestoreIntSampleData, 2, SwapIntValues, CopyIntValues, 0
DefineRestore RestoreColorSampleData, 8, SwapColorValues, CopyColorValues, 0
DefineRestore RestoreVMatrixSampleData, 14, SwapVMatrixValues, CopyVMatrixValues, 0
DefineRestore RestoreVector2SampleData, 9, SwapVector2Values, CopyVector2Values, 1
DefineRestore RestoreVector4SampleData, 11, SwapVector4Values, CopyVector4Values, 0
DefineRestore RestoreQAngleSampleData, 12, SwapQAngleValues, CopyQAngleValues, 1
DefineRestore RestoreStringSampleData, 5, SwapStringValues, CopyStringValues, 0
DefineRestore RestoreTimeSampleData, 7, SwapTimeValues, CopyTimeValues, 0

END
