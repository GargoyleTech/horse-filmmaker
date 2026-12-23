.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN LockChanges:NEAR
EXTERN PreventName:DWORD
EXTERN AddAttribute:NEAR
EXTERN AllocateData:NEAR
EXTERN ChildrenName:DWORD
EXTERN GetAttribute:NEAR
EXTERN GetArray:NEAR
EXTERN ChildName:DWORD
EXTERN DefaultAttributeValue:DWORD
EXTERN DefaultElementValue:DWORD
.code
PUBLIC PreventLookupRecursive
PreventLookupRecursive PROC
loc_105e82c0:
    push ebp
loc_105e82c1:
    mov ebp, esp
loc_105e82c3:
    push ecx
loc_105e82c4:
    push esi
loc_105e82c5:
    mov esi, dword ptr [ebp + 8]
loc_105e82c8:
    mov dword ptr [ebp - 4], ecx
loc_105e82cb:
    test esi, esi
loc_105e82cd:
    je loc_105e837d
loc_105e82d3:
    push edi
loc_105e82d4:
    push 1
loc_105e82d6:
    mov ecx, esi
loc_105e82d8:
    call LockChanges
loc_105e82dd:
    push OFFSET PreventName
loc_105e82e2:
    mov ecx, esi
loc_105e82e4:
    call AddAttribute
loc_105e82e9:
    mov edi, eax
loc_105e82eb:
    push 4
loc_105e82ed:
    mov ecx, edi
loc_105e82ef:
    call AllocateData
loc_105e82f4:
    mov edi, dword ptr [edi + 8]
loc_105e82f7:
    test edi, edi
loc_105e82f9:
    je loc_105e8300
loc_105e82fb:
    mov al, byte ptr [ebp + 0ch]
loc_105e82fe:
    mov byte ptr [edi], al
loc_105e8300:
    push ebx
loc_105e8301:
    push 0
loc_105e8303:
    mov ecx, esi
loc_105e8305:
    call LockChanges
loc_105e830a:
    push OFFSET ChildrenName
loc_105e830f:
    mov ecx, esi
loc_105e8311:
    call GetAttribute
loc_105e8316:
    mov ecx, eax
loc_105e8318:
    call GetArray
loc_105e831d:
    mov edi, eax
loc_105e831f:
    mov ebx, dword ptr [edi + 0ch]
loc_105e8322:
    xor esi, esi
loc_105e8324:
    test ebx, ebx
loc_105e8326:
    jle loc_105e837b
loc_105e8328:
    jmp loc_105e8330
loc_105e832a:
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; six-byte alignment nop
loc_105e8330:
    mov ecx, dword ptr [edi]
loc_105e8332:
    mov ecx, dword ptr [ecx + esi*4]
loc_105e8335:
    push OFFSET ChildName
loc_105e833a:
    call GetAttribute
loc_105e833f:
    xor ecx, ecx
loc_105e8341:
    cmp eax, ecx
loc_105e8343:
    je loc_105e835c
loc_105e8345:
    cmp dword ptr [eax], 1
loc_105e8348:
    jne loc_105e834f
loc_105e834a:
    mov eax, dword ptr [eax + 8]
loc_105e834d:
    jmp loc_105e8367
loc_105e834f:
    mov dword ptr [DefaultAttributeValue], ecx
loc_105e8355:
    mov eax, OFFSET DefaultAttributeValue
loc_105e835a:
    jmp loc_105e8367
loc_105e835c:
    mov dword ptr [DefaultElementValue], ecx
loc_105e8362:
    mov eax, OFFSET DefaultElementValue
loc_105e8367:
    mov edx, dword ptr [ebp + 0ch]
loc_105e836a:
    mov eax, dword ptr [eax]
loc_105e836c:
    mov ecx, dword ptr [ebp - 4]
loc_105e836f:
    push edx
loc_105e8370:
    push eax
loc_105e8371:
    call PreventLookupRecursive
loc_105e8376:
    inc esi
loc_105e8377:
    cmp esi, ebx
loc_105e8379:
    jl loc_105e8330
loc_105e837b:
    pop ebx
loc_105e837c:
    pop edi
loc_105e837d:
    pop esi
loc_105e837e:
    mov esp, ebp
loc_105e8380:
    pop ebp
loc_105e8381:
    ret 8
PreventLookupRecursive ENDP
END

