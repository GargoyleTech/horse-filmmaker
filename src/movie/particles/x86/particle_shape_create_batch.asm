.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9cbb4:DWORD
EXTERN Vtable_b9cc54:DWORD
EXTERN Vtable_b9ccf4:DWORD
EXTERN Vtable_b9cd94:DWORD
.code
PUBLIC CreateRingWave
CreateRingWave PROC
loc_1062f720:
    push ebp
loc_1062f721:
    mov ebp, esp
loc_1062f723:
    push esi
loc_1062f724:
    push edi
loc_1062f725:
    push 0a0h
loc_1062f72a:
    mov edi, ecx
loc_1062f72c:
    call ParticleAlloc
loc_1062f731:
    mov esi, eax
loc_1062f733:
    add esp, 4
loc_1062f736:
    test esi, esi
loc_1062f738:
    je loc_1062f750
loc_1062f73a:
    lea ecx, [esi + 048h]
loc_1062f73d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062f743:
    call StringCtor
loc_1062f748:
    mov dword ptr [esi], OFFSET Vtable_b9cbb4
loc_1062f74e:
    jmp loc_1062f752
loc_1062f750:
    xor esi, esi
loc_1062f752:
    mov ecx, dword ptr [ebp + 8]
loc_1062f755:
    lea eax, [esi + 05ch]
loc_1062f758:
    push eax
loc_1062f759:
    push ecx
loc_1062f75a:
    mov dword ptr [esi + 058h], edi
loc_1062f75d:
    call CopyUniqueId
loc_1062f762:
    add esp, 8
loc_1062f765:
    pop edi
loc_1062f766:
    mov eax, esi
loc_1062f768:
    pop esi
loc_1062f769:
    pop ebp
loc_1062f76a:
    ret 4
CreateRingWave ENDP
PUBLIC CreateSpiralSphere
CreateSpiralSphere PROC
loc_1062f7f0:
    push ebp
loc_1062f7f1:
    mov ebp, esp
loc_1062f7f3:
    push esi
loc_1062f7f4:
    push edi
loc_1062f7f5:
    push 08ch
loc_1062f7fa:
    mov edi, ecx
loc_1062f7fc:
    call ParticleAlloc
loc_1062f801:
    mov esi, eax
loc_1062f803:
    add esp, 4
loc_1062f806:
    test esi, esi
loc_1062f808:
    je loc_1062f820
loc_1062f80a:
    lea ecx, [esi + 048h]
loc_1062f80d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062f813:
    call StringCtor
loc_1062f818:
    mov dword ptr [esi], OFFSET Vtable_b9cc54
loc_1062f81e:
    jmp loc_1062f822
loc_1062f820:
    xor esi, esi
loc_1062f822:
    mov ecx, dword ptr [ebp + 8]
loc_1062f825:
    lea eax, [esi + 05ch]
loc_1062f828:
    push eax
loc_1062f829:
    push ecx
loc_1062f82a:
    mov dword ptr [esi + 058h], edi
loc_1062f82d:
    call CopyUniqueId
loc_1062f832:
    add esp, 8
loc_1062f835:
    pop edi
loc_1062f836:
    mov eax, esi
loc_1062f838:
    pop esi
loc_1062f839:
    pop ebp
loc_1062f83a:
    ret 4
CreateSpiralSphere ENDP
PUBLIC CreateEpitrochoid
CreateEpitrochoid PROC
loc_1062f8c0:
    push ebp
loc_1062f8c1:
    mov ebp, esp
loc_1062f8c3:
    push esi
loc_1062f8c4:
    push edi
loc_1062f8c5:
    push 094h
loc_1062f8ca:
    mov edi, ecx
loc_1062f8cc:
    call ParticleAlloc
loc_1062f8d1:
    mov esi, eax
loc_1062f8d3:
    add esp, 4
loc_1062f8d6:
    test esi, esi
loc_1062f8d8:
    je loc_1062f8f0
loc_1062f8da:
    lea ecx, [esi + 048h]
loc_1062f8dd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062f8e3:
    call StringCtor
loc_1062f8e8:
    mov dword ptr [esi], OFFSET Vtable_b9ccf4
loc_1062f8ee:
    jmp loc_1062f8f2
loc_1062f8f0:
    xor esi, esi
loc_1062f8f2:
    mov ecx, dword ptr [ebp + 8]
loc_1062f8f5:
    lea eax, [esi + 05ch]
loc_1062f8f8:
    push eax
loc_1062f8f9:
    push ecx
loc_1062f8fa:
    mov dword ptr [esi + 058h], edi
loc_1062f8fd:
    call CopyUniqueId
loc_1062f902:
    add esp, 8
loc_1062f905:
    pop edi
loc_1062f906:
    mov eax, esi
loc_1062f908:
    pop esi
loc_1062f909:
    pop ebp
loc_1062f90a:
    ret 4
CreateEpitrochoid ENDP
PUBLIC CreatePhyllotaxis
CreatePhyllotaxis PROC
loc_1062f990:
    push ebp
loc_1062f991:
    mov ebp, esp
loc_1062f993:
    push esi
loc_1062f994:
    push edi
loc_1062f995:
    push 0a4h
loc_1062f99a:
    mov edi, ecx
loc_1062f99c:
    call ParticleAlloc
loc_1062f9a1:
    mov esi, eax
loc_1062f9a3:
    add esp, 4
loc_1062f9a6:
    test esi, esi
loc_1062f9a8:
    je loc_1062f9c0
loc_1062f9aa:
    lea ecx, [esi + 048h]
loc_1062f9ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062f9b3:
    call StringCtor
loc_1062f9b8:
    mov dword ptr [esi], OFFSET Vtable_b9cd94
loc_1062f9be:
    jmp loc_1062f9c2
loc_1062f9c0:
    xor esi, esi
loc_1062f9c2:
    mov ecx, dword ptr [ebp + 8]
loc_1062f9c5:
    lea eax, [esi + 05ch]
loc_1062f9c8:
    push eax
loc_1062f9c9:
    push ecx
loc_1062f9ca:
    mov dword ptr [esi + 058h], edi
loc_1062f9cd:
    call CopyUniqueId
loc_1062f9d2:
    add esp, 8
loc_1062f9d5:
    pop edi
loc_1062f9d6:
    mov eax, esi
loc_1062f9d8:
    pop esi
loc_1062f9d9:
    pop ebp
loc_1062f9da:
    ret 4
CreatePhyllotaxis ENDP
END
