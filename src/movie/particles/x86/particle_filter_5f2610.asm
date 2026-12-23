.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN BaseVtable:DWORD
EXTERN ClassVtable:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN StringCtor:NEAR
EXTERN GetFilter:NEAR
EXTERN CheckCookie:NEAR
.code
PUBLIC FilterDistance
FilterDistance PROC
loc_105f2610:
    push ebp
loc_105f2611:
    mov ebp, esp
loc_105f2613:
    sub esp, 090h
loc_105f2619:
    mov eax, dword ptr [SecurityCookie]
loc_105f261e:
    xor eax, ebp
loc_105f2620:
    mov dword ptr [ebp - 4], eax
loc_105f2623:
    push esi
loc_105f2624:
    lea ecx, [ebp - 048h]
loc_105f2627:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105f2631:
    call StringCtor
loc_105f2636:
    lea ecx, [ebp - 090h]
loc_105f263c:
    mov dword ptr [ebp - 090h], OFFSET ClassVtable
loc_105f2646:
    call GetFilter
loc_105f264b:
    cmp dword ptr [ebp - 040h], 0
loc_105f264f:
    mov esi, eax
loc_105f2651:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105f265b:
    jl loc_105f2676
loc_105f265d:
    mov eax, dword ptr [ebp - 048h]
loc_105f2660:
    test eax, eax
loc_105f2662:
    je loc_105f2674
loc_105f2664:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f266a:
    mov ecx, dword ptr [ecx]
loc_105f266c:
    mov edx, dword ptr [ecx]
loc_105f266e:
    push eax
loc_105f266f:
    mov eax, dword ptr [edx + 014h]
loc_105f2672:
    call eax
loc_105f2674:
    mov eax, esi
loc_105f2676:
    mov ecx, dword ptr [ebp - 4]
loc_105f2679:
    xor ecx, ebp
loc_105f267b:
    pop esi
loc_105f267c:
    call CheckCookie
loc_105f2681:
    mov esp, ebp
loc_105f2683:
    pop ebp
loc_105f2684:
    ret 
FilterDistance ENDP
END

