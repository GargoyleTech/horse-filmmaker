; Float channel-to-preset sampling, RVA 3f7e20.
.686p
.model flat
OPTION CASEMAP:NONE
EXTERN GetChannel: NEAR
EXTERN FindControl: NEAR
EXTERN ArrayCtor: NEAR
EXTERN FloatInit: NEAR
EXTERN TimeInit: NEAR
EXTERN GetLog: NEAR
EXTERN IsEmpty: NEAR
EXTERN ToChild: NEAR
EXTERN TimeAppend: NEAR
EXTERN GetValue: NEAR
EXTERN FloatAppend: NEAR
EXTERN KeyCount: NEAR
EXTERN FromChild: NEAR
EXTERN KeyValue: NEAR
EXTERN InputValue: NEAR
EXTERN FindClip: NEAR
EXTERN EmptyString: DWORD
EXTERN FloatClass: DWORD
EXTERN ChannelsString: DWORD
.code
PUBLIC SampleFloatChannel
SampleFloatChannel PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 024h
    push     ebx
    mov      ebx, dword ptr [ebp + 8]
    push     esi
    push     edi
    test     ebx, ebx
    je       NEAR PTR L_103f8005
    mov      esi, dword ptr [ebp + 014h]
    test     esi, esi
    je       NEAR PTR L_103f8005
    mov      eax, dword ptr [ebp + 018h]
    push     eax
    mov      ecx, esi
    call     GetChannel
    mov      edi, eax
    test     edi, edi
    je       NEAR PTR L_103f8005
    mov      eax, dword ptr [esi + 014h]
    cmp      eax, -1
    jne      SHORT L_103f7e61
    mov      eax, OFFSET EmptyString
L_103f7e61:
    push     eax
    mov      ecx, ebx
    call     FindControl
    lea      ecx, [ebp - 024h]
    mov      esi, eax
    call     ArrayCtor
    mov      ecx, dword ptr [ebp + 0ch]
    push     1
    push     ecx
    push     esi
    lea      ecx, [ebp - 024h]
    call     FloatInit
    lea      ecx, [ebp - 01ch]
    call     ArrayCtor
    mov      edx, dword ptr [ebp + 010h]
    push     1
    push     edx
    push     esi
    lea      ecx, [ebp - 01ch]
    call     TimeInit
    mov      ecx, edi
    call     GetLog
    mov      esi, eax
    test     esi, esi
    je       SHORT L_103f7ebe
    push     ecx
    mov      ecx, dword ptr [FloatClass]
    mov      eax, esp
    mov      dword ptr [eax], ecx
    mov      edx, dword ptr [esi]
    mov      eax, dword ptr [edx + 010h]
    mov      ecx, esi
    call     eax
    test     al, al
    jne      SHORT L_103f7ec0
L_103f7ebe:
    xor      esi, esi
L_103f7ec0:
    push     0
    push     1
    lea      eax, [edi + 4]
    push     OFFSET ChannelsString
    push     eax
    call     FindClip
    add      esp, 010h
    mov      ebx, eax
    test     esi, esi
    je       NEAR PTR L_103f7fdb
    mov      ecx, esi
    call     IsEmpty
    test     al, al
    jne      NEAR PTR L_103f7fdb
    test     ebx, ebx
    je       NEAR PTR L_103f7fdb
    mov      ecx, dword ptr [ebp + 020h]
    push     0
    push     ecx
    lea      edx, [ebp + 8]
    push     edx
    mov      ecx, ebx
    call     ToChild
    mov      eax, dword ptr [ebp + 024h]
    push     0
    push     eax
    lea      ecx, [ebp - 8]
    push     ecx
    mov      ecx, ebx
    call     ToChild
    mov      edx, dword ptr [ebp + 020h]
    sub      edx, dword ptr [ebp + 01ch]
    lea      eax, [ebp - 4]
    push     eax
    lea      ecx, [ebp - 01ch]
    mov      dword ptr [ebp - 4], edx
    call     TimeAppend
    mov      ecx, dword ptr [ebp + 8]
    push     ecx
    mov      ecx, esi
    call     GetValue
    push     eax
    lea      ecx, [ebp - 024h]
    call     FloatAppend
    mov      ecx, esi
    call     KeyCount
    xor      edi, edi
    mov      dword ptr [ebp - 010h], eax
    test     eax, eax
    jle      SHORT L_103f7fab
L_103f7f51:
    mov      edx, dword ptr [esi]
    mov      edx, dword ptr [edx + 0ach]
    push     edi
    lea      eax, [ebp - 4]
    push     eax
    mov      ecx, esi
    call     edx
    mov      eax, dword ptr [ebp - 4]
    cmp      eax, dword ptr [ebp + 8]
    jle      SHORT L_103f7fa5
    cmp      eax, dword ptr [ebp - 8]
    jge      SHORT L_103f7fab
    push     0
    push     eax
    lea      eax, [ebp - 014h]
    push     eax
    mov      ecx, ebx
    call     FromChild
    mov      eax, dword ptr [eax]
    mov      dword ptr [ebp - 4], eax
    sub      eax, dword ptr [ebp + 01ch]
    lea      ecx, [ebp - 0ch]
    push     ecx
    lea      ecx, [ebp - 01ch]
    mov      dword ptr [ebp - 0ch], eax
    call     TimeAppend
    push     edi
    mov      ecx, esi
    call     KeyValue
    push     eax
    lea      ecx, [ebp - 024h]
    call     FloatAppend
L_103f7fa5:
    inc      edi
    cmp      edi, dword ptr [ebp - 010h]
    jl       SHORT L_103f7f51
L_103f7fab:
    mov      edx, dword ptr [ebp + 024h]
    sub      edx, dword ptr [ebp + 01ch]
    lea      eax, [ebp - 010h]
    push     eax
    lea      ecx, [ebp - 01ch]
    mov      dword ptr [ebp - 010h], edx
    call     TimeAppend
    mov      ecx, dword ptr [ebp - 8]
    push     ecx
    mov      ecx, esi
    call     GetValue
    push     eax
    lea      ecx, [ebp - 024h]
    call     FloatAppend
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      
L_103f7fdb:
    lea      edx, [ebp - 010h]
    push     edx
    lea      ecx, [ebp - 01ch]
    mov      dword ptr [ebp - 010h], 0
    call     TimeAppend
    lea      eax, [ebp - 0ch]
    push     eax
    mov      ecx, edi
    call     InputValue
    lea      ecx, [ebp - 0ch]
    push     ecx
    lea      ecx, [ebp - 024h]
    call     FloatAppend
L_103f8005:
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      
SampleFloatChannel ENDP
END
