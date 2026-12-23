.686p
.model flat
OPTION CASEMAP:NONE

EXTERN DataModel:DWORD
EXTERN LogLayerClass:DWORD
EXTERN GraphCurve:BYTE
EXTERN EditLog:BYTE
EXTERN KeyTimes0:BYTE
EXTERN KeyTimes1:BYTE
EXTERN KeyTimes2:BYTE
EXTERN KeyTimes3:BYTE
EXTERN GetElementAttribute:NEAR
EXTERN GetLogAttribute:NEAR
EXTERN ConstructTimeArray:NEAR
EXTERN AttachTimeArray:NEAR
EXTERN SetExternalTime:NEAR
EXTERN SetInternalTime:NEAR

.code ChannelCode
PUBLIC ?OffsetSampleTimes@CDmeChannel@@QAEXVDmeTime_t@@@Z
?OffsetSampleTimes@CDmeChannel@@QAEXVDmeTime_t@@@Z PROC
    push ebp
    mov ebp, esp
    sub esp, 20h
    push esi
    mov esi, ecx
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [esi + 0a4h]
    mov eax, dword ptr [eax + 48h]
    push edi
    push edx
    call eax
    mov ecx, dword ptr [ebp + 8]
    push ecx
    mov ecx, eax
    call ?OffsetSampleTimes@CDmeLog@@QAEXVDmeTime_t@@@Z
    push OFFSET GraphCurve
    lea ecx, [esi + 4]
    call GetElementAttribute
    mov edi, eax
    mov dword ptr [ebp - 4], edi
    test edi, edi
    je near ptr channel_done
    push ebx
    push OFFSET EditLog
    mov ecx, edi
    call GetLogAttribute
    mov ebx, eax
    test ebx, ebx
    je short graph_key_times
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi + 0a4h]
    mov edx, dword ptr [edx + 48h]
    push eax
    call edx
    cmp ebx, eax
    je short graph_key_times
    mov eax, dword ptr [ebp + 8]
    push eax
    mov ecx, ebx
    call ?OffsetSampleTimes@CDmeLog@@QAEXVDmeTime_t@@@Z
graph_key_times:
    mov dword ptr [ebp - 20h], OFFSET KeyTimes0
    mov dword ptr [ebp - 1ch], OFFSET KeyTimes1
    mov dword ptr [ebp - 18h], OFFSET KeyTimes2
    mov dword ptr [ebp - 14h], OFFSET KeyTimes3
    xor ebx, ebx
    jmp short component_first
    db 8dh, 0a4h, 24h, 0, 0, 0, 0  ; MSVC's seven-byte LEA alignment
next_component:
    mov edi, dword ptr [ebp - 4]
component_first:
    lea ecx, [ebp - 10h]
    call ConstructTimeArray
    mov ecx, dword ptr [ebp + ebx*4 - 20h]
    push 0
    push ecx
    push edi
    lea ecx, [ebp - 10h]
    call AttachTimeArray
    mov edx, dword ptr [ebp - 10h]
    mov edi, dword ptr [edx + 0ch]
    xor esi, esi
    test edi, edi
    jle short component_done
next_graph_key:
    mov eax, dword ptr [ebp - 10h]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ecx + esi*4]
    add eax, dword ptr [ebp + 8]
    lea ecx, [ebp - 10h]
    mov dword ptr [ebp - 8], eax
    lea eax, [ebp - 8]
    push eax
    push esi
    call SetExternalTime
    inc esi
    cmp esi, edi
    jl short next_graph_key
component_done:
    inc ebx
    cmp ebx, 4
    jb short next_component
    pop ebx
channel_done:
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    ret 4
?OffsetSampleTimes@CDmeChannel@@QAEXVDmeTime_t@@@Z ENDP

.code LogCode
PUBLIC ?OffsetSampleTimes@CDmeLog@@QAEXVDmeTime_t@@@Z
?OffsetSampleTimes@CDmeLog@@QAEXVDmeTime_t@@@Z PROC
    push ebp
    mov ebp, esp
    sub esp, 10h
    mov edx, dword ptr [ecx + 68h]
    push ebx
    xor eax, eax
    push esi
    push edi
    mov dword ptr [ebp - 8], ecx
    mov dword ptr [ebp - 10h], edx
    mov dword ptr [ebp - 4], eax
    test edx, edx
    jle short bookmarks
    jmp short next_layer
    db 8dh, 49h, 0                    ; MSVC's three-byte LEA alignment
next_layer:
    mov ecx, dword ptr [ecx + 5ch]
    mov eax, dword ptr [ecx + eax*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 48h]
    call eax
    mov edi, eax
    test edi, edi
    je short layer_done
    push ecx
    mov ecx, dword ptr [LogLayerClass]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 10h]
    mov ecx, edi
    call eax
    test al, al
    je short layer_done
    mov ebx, dword ptr [edi + 74h]
    xor esi, esi
    test ebx, ebx
    jle short layer_done
    jmp short next_layer_key
    db 8dh, 49h, 0
next_layer_key:
    mov ecx, dword ptr [edi + 68h]
    mov eax, dword ptr [ecx + esi*4]
    add eax, dword ptr [ebp + 8]
    lea ecx, [edi + 68h]
    mov dword ptr [ebp - 0ch], eax
    lea eax, [ebp - 0ch]
    push eax
    push esi
    call SetInternalTime
    inc esi
    cmp esi, ebx
    jl short next_layer_key
layer_done:
    mov eax, dword ptr [ebp - 4]
    mov ecx, dword ptr [ebp - 8]
    inc eax
    mov dword ptr [ebp - 4], eax
    cmp eax, dword ptr [ebp - 10h]
    jl short next_layer
bookmarks:
    lea edi, [ecx + 84h]
    mov dword ptr [ebp - 8], 4
    db 8dh, 9bh, 0, 0, 0, 0           ; MSVC's six-byte LEA alignment
next_bookmark_component:
    mov ebx, dword ptr [edi + 0ch]
    xor esi, esi
    test ebx, ebx
    jle short bookmark_component_done
    db 8dh, 0a4h, 24h, 0, 0, 0, 0
next_bookmark:
    mov ecx, dword ptr [edi]
    mov eax, dword ptr [ecx + esi*4]
    add eax, dword ptr [ebp + 8]
    mov ecx, edi
    mov dword ptr [ebp - 10h], eax
    lea eax, [ebp - 10h]
    push eax
    push esi
    call SetInternalTime
    inc esi
    cmp esi, ebx
    jl short next_bookmark
bookmark_component_done:
    add edi, 18h
    dec dword ptr [ebp - 8]
    jne short next_bookmark_component
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
?OffsetSampleTimes@CDmeLog@@QAEXVDmeTime_t@@@Z ENDP
END
