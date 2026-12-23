; CDmAnimUtils::RecordChannels, RVA 3f82c0.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN StartModification: NEAR
EXTERN StartRecording: NEAR
EXTERN BuildStack: NEAR
EXTERN ToChild: NEAR
EXTERN SetTime: NEAR
EXTERN GetMode: NEAR
EXTERN SetMode: NEAR
EXTERN AddChannel: NEAR
EXTERN PurgeStack: NEAR
EXTERN FinishRecording: NEAR
EXTERN FinishModification: NEAR
EXTERN RecordingMgr: DWORD
EXTERN RecordText: DWORD
EXTERN __imp__g_pMemAlloc: DWORD
.code
PUBLIC RecordChannels
RecordChannels PROC
    push ebp
    mov ebp, esp
    sub esp, 03ch
    mov eax, dword ptr [ebp + 8]
    push ebx
    push esi
    mov esi, dword ptr [eax + 0ch]
    xor ebx, ebx
    mov dword ptr [ebp - 0ch], esi
    cmp esi, ebx
    je NEAR PTR L_103f8428
    mov ecx, dword ptr [ebp + 0ch]
    push edi
    push ebx
    push ecx
    mov ecx, dword ptr [RecordingMgr]
    call StartModification
    mov ecx, dword ptr [RecordingMgr]
    push ebx
    push ebx
    push ebx
    push ebx
    mov edi, 080000000h
    mov eax, edi
    push eax
    push ebx
    push OFFSET RecordText
    call StartRecording
    xor eax, eax
    mov dword ptr [ebp - 4], eax
    cmp esi, ebx
    jle NEAR PTR L_103f83fa
L_103f8316:
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [edx]
    mov esi, dword ptr [ecx + eax*4]
    cmp esi, ebx
    je NEAR PTR L_103f83ea
    mov edx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ebp + 014h]
    push edx
    push eax
    lea ecx, [ebp - 03ch]
    push ecx
    mov ecx, esi
    mov dword ptr [ebp - 03ch], ebx
    mov dword ptr [ebp - 038h], ebx
    mov dword ptr [ebp - 034h], ebx
    mov dword ptr [ebp - 030h], ebx
    mov dword ptr [ebp - 02ch], ebx
    mov dword ptr [ebp - 028h], edi
    mov dword ptr [ebp - 024h], edi
    mov dword ptr [ebp - 020h], edi
    mov word ptr [ebp - 014h], 0100h
    call BuildStack
    mov edx, dword ptr [ebp + 0ch]
    mov eax, dword ptr [edx + 034h]
    push 1
    push eax
    lea ecx, [ebp - 8]
    push ecx
    lea ecx, [ebp - 03ch]
    call ToChild
    mov edx, dword ptr [ebp - 8]
    push edx
    mov ecx, esi
    call SetTime
    mov ecx, dword ptr [RecordingMgr]
    call GetMode
    mov edi, eax
    mov eax, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [eax + 038h]
    push ecx
    mov ecx, dword ptr [RecordingMgr]
    call SetMode
    mov edx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ebp + 014h]
    mov ecx, dword ptr [RecordingMgr]
    push edx
    push eax
    push 7
    push esi
    call AddChannel
    mov ecx, dword ptr [RecordingMgr]
    push edi
    call SetMode
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 8]
    mov ecx, esi
    call eax
    lea ecx, [ebp - 03ch]
    call PurgeStack
    cmp dword ptr [ebp - 034h], ebx
    jl SHORT L_103f83e5
    mov eax, dword ptr [ebp - 03ch]
    cmp eax, ebx
    je SHORT L_103f83e5
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_103f83e5:
    mov edi, 080000000h
L_103f83ea:
    mov eax, dword ptr [ebp - 4]
    inc eax
    mov dword ptr [ebp - 4], eax
    cmp eax, dword ptr [ebp - 0ch]
    jl NEAR PTR L_103f8316
L_103f83fa:
    push ebx
    push 1
    push 1
    push ecx
    mov ecx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [ecx + 020h]
    mov ecx, dword ptr [RecordingMgr]
    movss dword ptr [esp], xmm0
    call FinishRecording
    mov ecx, dword ptr [RecordingMgr]
    push 1
    push 1
    call FinishModification
    pop edi
L_103f8428:
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
RecordChannels ENDP
END

