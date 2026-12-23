.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9d834:DWORD
EXTERN Vtable_b9d8d4:DWORD
EXTERN Vtable_b9d974:DWORD
EXTERN Vtable_b9da14:DWORD
EXTERN Vtable_b9dabc:DWORD
EXTERN Vtable_b9db64:DWORD
.code
PUBLIC CreateRandomAlphaWindow
CreateRandomAlphaWindow PROC
loc_10630740:
    push ebp
loc_10630741:
    mov ebp, esp
loc_10630743:
    push esi
loc_10630744:
    push edi
loc_10630745:
    push 07ch
loc_1063074a:
    mov edi, ecx
loc_1063074c:
    call ParticleAlloc
loc_10630751:
    mov esi, eax
loc_10630753:
    add esp, 4
loc_10630756:
    test esi, esi
loc_10630758:
    je loc_10630770
loc_1063075a:
    lea ecx, [esi + 048h]
loc_1063075d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630763:
    call StringCtor
loc_10630768:
    mov dword ptr [esi], OFFSET Vtable_b9d834
loc_1063076e:
    jmp loc_10630772
loc_10630770:
    xor esi, esi
loc_10630772:
    mov ecx, dword ptr [ebp + 8]
loc_10630775:
    lea eax, [esi + 05ch]
loc_10630778:
    push eax
loc_10630779:
    push ecx
loc_1063077a:
    mov dword ptr [esi + 058h], edi
loc_1063077d:
    call CopyUniqueId
loc_10630782:
    add esp, 8
loc_10630785:
    pop edi
loc_10630786:
    mov eax, esi
loc_10630788:
    pop esi
loc_10630789:
    pop ebp
loc_1063078a:
    ret 4
CreateRandomAlphaWindow ENDP
PUBLIC CreateRandomRadius
CreateRandomRadius PROC
loc_10630800:
    push ebp
loc_10630801:
    mov ebp, esp
loc_10630803:
    push esi
loc_10630804:
    push edi
loc_10630805:
    push 07ch
loc_1063080a:
    mov edi, ecx
loc_1063080c:
    call ParticleAlloc
loc_10630811:
    mov esi, eax
loc_10630813:
    add esp, 4
loc_10630816:
    test esi, esi
loc_10630818:
    je loc_10630830
loc_1063081a:
    lea ecx, [esi + 048h]
loc_1063081d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630823:
    call StringCtor
loc_10630828:
    mov dword ptr [esi], OFFSET Vtable_b9d8d4
loc_1063082e:
    jmp loc_10630832
loc_10630830:
    xor esi, esi
loc_10630832:
    mov ecx, dword ptr [ebp + 8]
loc_10630835:
    lea eax, [esi + 05ch]
loc_10630838:
    push eax
loc_10630839:
    push ecx
loc_1063083a:
    mov dword ptr [esi + 058h], edi
loc_1063083d:
    call CopyUniqueId
loc_10630842:
    add esp, 8
loc_10630845:
    pop edi
loc_10630846:
    mov eax, esi
loc_10630848:
    pop esi
loc_10630849:
    pop ebp
loc_1063084a:
    ret 4
CreateRandomRadius ENDP
PUBLIC CreateRandomAlpha
CreateRandomAlpha PROC
loc_106308c0:
    push ebp
loc_106308c1:
    mov ebp, esp
loc_106308c3:
    push esi
loc_106308c4:
    push edi
loc_106308c5:
    push 088h
loc_106308ca:
    mov edi, ecx
loc_106308cc:
    call ParticleAlloc
loc_106308d1:
    mov esi, eax
loc_106308d3:
    add esp, 4
loc_106308d6:
    test esi, esi
loc_106308d8:
    je loc_106308f0
loc_106308da:
    lea ecx, [esi + 048h]
loc_106308dd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106308e3:
    call StringCtor
loc_106308e8:
    mov dword ptr [esi], OFFSET Vtable_b9d974
loc_106308ee:
    jmp loc_106308f2
loc_106308f0:
    xor esi, esi
loc_106308f2:
    mov ecx, dword ptr [ebp + 8]
loc_106308f5:
    lea eax, [esi + 05ch]
loc_106308f8:
    push eax
loc_106308f9:
    push ecx
loc_106308fa:
    mov dword ptr [esi + 058h], edi
loc_106308fd:
    call CopyUniqueId
loc_10630902:
    add esp, 8
loc_10630905:
    pop edi
loc_10630906:
    mov eax, esi
loc_10630908:
    pop esi
loc_10630909:
    pop ebp
loc_1063090a:
    ret 4
CreateRandomAlpha ENDP
PUBLIC CreateRandomRotation
CreateRandomRotation PROC
loc_10630990:
    push ebp
loc_10630991:
    mov ebp, esp
loc_10630993:
    push esi
loc_10630994:
    push edi
loc_10630995:
    push 094h
loc_1063099a:
    mov edi, ecx
loc_1063099c:
    call ParticleAlloc
loc_106309a1:
    mov esi, eax
loc_106309a3:
    add esp, 4
loc_106309a6:
    test esi, esi
loc_106309a8:
    je loc_106309c0
loc_106309aa:
    lea ecx, [esi + 048h]
loc_106309ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106309b3:
    call StringCtor
loc_106309b8:
    mov dword ptr [esi], OFFSET Vtable_b9da14
loc_106309be:
    jmp loc_106309c2
loc_106309c0:
    xor esi, esi
loc_106309c2:
    mov ecx, dword ptr [ebp + 8]
loc_106309c5:
    lea eax, [esi + 05ch]
loc_106309c8:
    push eax
loc_106309c9:
    push ecx
loc_106309ca:
    mov dword ptr [esi + 058h], edi
loc_106309cd:
    call CopyUniqueId
loc_106309d2:
    add esp, 8
loc_106309d5:
    pop edi
loc_106309d6:
    mov eax, esi
loc_106309d8:
    pop esi
loc_106309d9:
    pop ebp
loc_106309da:
    ret 4
CreateRandomRotation ENDP
PUBLIC CreateRandomRotationSpeed
CreateRandomRotationSpeed PROC
loc_10630a60:
    push ebp
loc_10630a61:
    mov ebp, esp
loc_10630a63:
    push esi
loc_10630a64:
    push edi
loc_10630a65:
    push 094h
loc_10630a6a:
    mov edi, ecx
loc_10630a6c:
    call ParticleAlloc
loc_10630a71:
    mov esi, eax
loc_10630a73:
    add esp, 4
loc_10630a76:
    test esi, esi
loc_10630a78:
    je loc_10630a90
loc_10630a7a:
    lea ecx, [esi + 048h]
loc_10630a7d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630a83:
    call StringCtor
loc_10630a88:
    mov dword ptr [esi], OFFSET Vtable_b9dabc
loc_10630a8e:
    jmp loc_10630a92
loc_10630a90:
    xor esi, esi
loc_10630a92:
    mov ecx, dword ptr [ebp + 8]
loc_10630a95:
    lea eax, [esi + 05ch]
loc_10630a98:
    push eax
loc_10630a99:
    push ecx
loc_10630a9a:
    mov dword ptr [esi + 058h], edi
loc_10630a9d:
    call CopyUniqueId
loc_10630aa2:
    add esp, 8
loc_10630aa5:
    pop edi
loc_10630aa6:
    mov eax, esi
loc_10630aa8:
    pop esi
loc_10630aa9:
    pop ebp
loc_10630aaa:
    ret 4
CreateRandomRotationSpeed ENDP
PUBLIC CreateRandomYaw
CreateRandomYaw PROC
loc_10630b30:
    push ebp
loc_10630b31:
    mov ebp, esp
loc_10630b33:
    push esi
loc_10630b34:
    push edi
loc_10630b35:
    push 094h
loc_10630b3a:
    mov edi, ecx
loc_10630b3c:
    call ParticleAlloc
loc_10630b41:
    mov esi, eax
loc_10630b43:
    add esp, 4
loc_10630b46:
    test esi, esi
loc_10630b48:
    je loc_10630b60
loc_10630b4a:
    lea ecx, [esi + 048h]
loc_10630b4d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630b53:
    call StringCtor
loc_10630b58:
    mov dword ptr [esi], OFFSET Vtable_b9db64
loc_10630b5e:
    jmp loc_10630b62
loc_10630b60:
    xor esi, esi
loc_10630b62:
    mov ecx, dword ptr [ebp + 8]
loc_10630b65:
    lea eax, [esi + 05ch]
loc_10630b68:
    push eax
loc_10630b69:
    push ecx
loc_10630b6a:
    mov dword ptr [esi + 058h], edi
loc_10630b6d:
    call CopyUniqueId
loc_10630b72:
    add esp, 8
loc_10630b75:
    pop edi
loc_10630b76:
    mov eax, esi
loc_10630b78:
    pop esi
loc_10630b79:
    pop ebp
loc_10630b7a:
    ret 4
CreateRandomYaw ENDP
END
