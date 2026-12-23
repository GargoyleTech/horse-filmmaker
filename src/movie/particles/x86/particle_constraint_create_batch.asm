.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9987c:DWORD
EXTERN Vtable_b9991c:DWORD
EXTERN Vtable_b999bc:DWORD
EXTERN Vtable_b99b9c:DWORD
.code
PUBLIC CreateConstrainDistance
CreateConstrainDistance PROC
loc_105f25c0:
    push ebp
loc_105f25c1:
    mov ebp, esp
loc_105f25c3:
    push esi
loc_105f25c4:
    push edi
loc_105f25c5:
    push 08ch
loc_105f25ca:
    mov edi, ecx
loc_105f25cc:
    call ParticleAlloc
loc_105f25d1:
    mov esi, eax
loc_105f25d3:
    add esp, 4
loc_105f25d6:
    test esi, esi
loc_105f25d8:
    je loc_105f25f0
loc_105f25da:
    lea ecx, [esi + 048h]
loc_105f25dd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f25e3:
    call StringCtor
loc_105f25e8:
    mov dword ptr [esi], OFFSET Vtable_b9987c
loc_105f25ee:
    jmp loc_105f25f2
loc_105f25f0:
    xor esi, esi
loc_105f25f2:
    mov ecx, dword ptr [ebp + 8]
loc_105f25f5:
    lea eax, [esi + 05ch]
loc_105f25f8:
    push eax
loc_105f25f9:
    push ecx
loc_105f25fa:
    mov dword ptr [esi + 058h], edi
loc_105f25fd:
    call CopyUniqueId
loc_105f2602:
    add esp, 8
loc_105f2605:
    pop edi
loc_105f2606:
    mov eax, esi
loc_105f2608:
    pop esi
loc_105f2609:
    pop ebp
loc_105f260a:
    ret 4
CreateConstrainDistance ENDP
PUBLIC CreateConstrainPath
CreateConstrainPath PROC
loc_105f2690:
    push ebp
loc_105f2691:
    mov ebp, esp
loc_105f2693:
    push esi
loc_105f2694:
    push edi
loc_105f2695:
    push 098h
loc_105f269a:
    mov edi, ecx
loc_105f269c:
    call ParticleAlloc
loc_105f26a1:
    mov esi, eax
loc_105f26a3:
    add esp, 4
loc_105f26a6:
    test esi, esi
loc_105f26a8:
    je loc_105f26c0
loc_105f26aa:
    lea ecx, [esi + 048h]
loc_105f26ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f26b3:
    call StringCtor
loc_105f26b8:
    mov dword ptr [esi], OFFSET Vtable_b9991c
loc_105f26be:
    jmp loc_105f26c2
loc_105f26c0:
    xor esi, esi
loc_105f26c2:
    mov ecx, dword ptr [ebp + 8]
loc_105f26c5:
    lea eax, [esi + 05ch]
loc_105f26c8:
    push eax
loc_105f26c9:
    push ecx
loc_105f26ca:
    mov dword ptr [esi + 058h], edi
loc_105f26cd:
    call CopyUniqueId
loc_105f26d2:
    add esp, 8
loc_105f26d5:
    pop edi
loc_105f26d6:
    mov eax, esi
loc_105f26d8:
    pop esi
loc_105f26d9:
    pop ebp
loc_105f26da:
    ret 4
CreateConstrainPath ENDP
PUBLIC CreatePlanar
CreatePlanar PROC
loc_105f2760:
    push ebp
loc_105f2761:
    mov ebp, esp
loc_105f2763:
    push esi
loc_105f2764:
    push edi
loc_105f2765:
    push 08ch
loc_105f276a:
    mov edi, ecx
loc_105f276c:
    call ParticleAlloc
loc_105f2771:
    mov esi, eax
loc_105f2773:
    add esp, 4
loc_105f2776:
    test esi, esi
loc_105f2778:
    je loc_105f2790
loc_105f277a:
    lea ecx, [esi + 048h]
loc_105f277d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f2783:
    call StringCtor
loc_105f2788:
    mov dword ptr [esi], OFFSET Vtable_b999bc
loc_105f278e:
    jmp loc_105f2792
loc_105f2790:
    xor esi, esi
loc_105f2792:
    mov ecx, dword ptr [ebp + 8]
loc_105f2795:
    lea eax, [esi + 05ch]
loc_105f2798:
    push eax
loc_105f2799:
    push ecx
loc_105f279a:
    mov dword ptr [esi + 058h], edi
loc_105f279d:
    call CopyUniqueId
loc_105f27a2:
    add esp, 8
loc_105f27a5:
    pop edi
loc_105f27a6:
    mov eax, esi
loc_105f27a8:
    pop esi
loc_105f27a9:
    pop ebp
loc_105f27aa:
    ret 4
CreatePlanar ENDP
PUBLIC CreateBox
CreateBox PROC
loc_105f29c0:
    push ebp
loc_105f29c1:
    mov ebp, esp
loc_105f29c3:
    push esi
loc_105f29c4:
    push edi
loc_105f29c5:
    push 088h
loc_105f29ca:
    mov edi, ecx
loc_105f29cc:
    call ParticleAlloc
loc_105f29d1:
    mov esi, eax
loc_105f29d3:
    add esp, 4
loc_105f29d6:
    test esi, esi
loc_105f29d8:
    je loc_105f29f0
loc_105f29da:
    lea ecx, [esi + 048h]
loc_105f29dd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f29e3:
    call StringCtor
loc_105f29e8:
    mov dword ptr [esi], OFFSET Vtable_b99b9c
loc_105f29ee:
    jmp loc_105f29f2
loc_105f29f0:
    xor esi, esi
loc_105f29f2:
    mov ecx, dword ptr [ebp + 8]
loc_105f29f5:
    lea eax, [esi + 05ch]
loc_105f29f8:
    push eax
loc_105f29f9:
    push ecx
loc_105f29fa:
    mov dword ptr [esi + 058h], edi
loc_105f29fd:
    call CopyUniqueId
loc_105f2a02:
    add esp, 8
loc_105f2a05:
    pop edi
loc_105f2a06:
    mov eax, esi
loc_105f2a08:
    pop esi
loc_105f2a09:
    pop ebp
loc_105f2a0a:
    ret 4
CreateBox ENDP
END
