; CDmeLogLayer helpers for finding, validating, and offsetting key times.
.686p
.model flat
option casemap:none

EXTERN SetTimeAttributeElement:PROC

.code
PUBLIC FindKeyRange
FindKeyRange PROC
    push ebp
    mov ebp, esp
    mov eax, [ebp + 14h]
    push ebx
    mov ebx, [ebp + 10h]
    mov dword ptr [ebx], 0
    mov dword ptr [eax], 0
    mov eax, [ecx + 74h]
    test eax, eax
    je short done
    mov edx, [ebp + 0Ch]
    push esi
    mov esi, [ecx + 68h]
    cmp [esi], edx
    jg short restore_esi
    push edi
    mov edi, [ebp + 8]
    cmp [esi + eax*4 - 4], edi
    jge short find_first
    pop edi
    pop esi
    mov [ebx], eax
    pop ebx
    pop ebp
    ret 10h
find_first:
    xor edx, edx
    test eax, eax
    jle short find_last
check_first:
    cmp [esi], edi
    jge short save_first
    inc edx
    add esi, 4
    cmp edx, eax
    jl short check_first
    jmp short find_last
save_first:
    mov [ebx], edx
find_last:
    dec eax
    js short restore_edi
    mov ecx, [ecx + 68h]
    lea ecx, [ecx + eax*4]
    ; Six-byte LEA used to align the backward scan.
    db 08Dh, 09Bh, 0, 0, 0, 0
check_last:
    mov edx, [ebp + 0Ch]
    cmp [ecx], edx
    jle short store_count
    sub ecx, 4
    dec eax
    jns short check_last
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret 10h
store_count:
    sub eax, [ebx]
    mov ecx, [ebp + 14h]
    inc eax
    mov [ecx], eax
restore_edi:
    pop edi
restore_esi:
    pop esi
done:
    pop ebx
    pop ebp
    ret 10h
FindKeyRange ENDP

PUBLIC AreKeysInTimeRange
AreKeysInTimeRange PROC
    push ebp
    mov ebp, esp
    push ebx
    push esi
    mov esi, [ecx + 74h]
    xor eax, eax
    push edi
    test esi, esi
    jle short inside
    mov edx, [ecx + 68h]
    mov ebx, [ebp + 0Ch]
    mov edi, [ebp + 8]
check_key:
    mov ecx, [edx]
    cmp ecx, edi
    jl short outside
    cmp ecx, ebx
    jg short outside
    inc eax
    add edx, 4
    cmp eax, esi
    jl short check_key
inside:
    pop edi
    pop esi
    mov al, 1
    pop ebx
    pop ebp
    ret 8
outside:
    pop edi
    pop esi
    xor al, al
    pop ebx
    pop ebp
    ret 8
AreKeysInTimeRange ENDP

PUBLIC OffsetSampleTimes
OffsetSampleTimes PROC
    push ebp
    mov ebp, esp
    push ecx
    push ebx
    mov ebx, [ecx + 74h]
    push esi
    xor esi, esi
    test ebx, ebx
    jle short cleanup
    push edi
    lea edi, [ecx + 68h]
next_sample:
    mov eax, [edi]
    mov eax, [eax + esi*4]
    add eax, [ebp + 8]
    lea edx, [ebp - 4]
    push edx
    push esi
    mov ecx, edi
    mov [ebp - 4], eax
    call SetTimeAttributeElement
    inc esi
    cmp esi, ebx
    jl short next_sample
    pop edi
cleanup:
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
OffsetSampleTimes ENDP
END
