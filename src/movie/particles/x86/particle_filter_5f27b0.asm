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
PUBLIC FilterPlanar
FilterPlanar PROC
loc_105f27b0:
    push ebp
loc_105f27b1:
    mov ebp, esp
loc_105f27b3:
    sub esp, 090h
loc_105f27b9:
    mov eax, dword ptr [SecurityCookie]
loc_105f27be:
    xor eax, ebp
loc_105f27c0:
    mov dword ptr [ebp - 4], eax
loc_105f27c3:
    push esi
loc_105f27c4:
    lea ecx, [ebp - 048h]
loc_105f27c7:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105f27d1:
    call StringCtor
loc_105f27d6:
    lea ecx, [ebp - 090h]
loc_105f27dc:
    mov dword ptr [ebp - 090h], OFFSET ClassVtable
loc_105f27e6:
    call GetFilter
loc_105f27eb:
    cmp dword ptr [ebp - 040h], 0
loc_105f27ef:
    mov esi, eax
loc_105f27f1:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105f27fb:
    jl loc_105f2816
loc_105f27fd:
    mov eax, dword ptr [ebp - 048h]
loc_105f2800:
    test eax, eax
loc_105f2802:
    je loc_105f2814
loc_105f2804:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f280a:
    mov ecx, dword ptr [ecx]
loc_105f280c:
    mov edx, dword ptr [ecx]
loc_105f280e:
    push eax
loc_105f280f:
    mov eax, dword ptr [edx + 014h]
loc_105f2812:
    call eax
loc_105f2814:
    mov eax, esi
loc_105f2816:
    mov ecx, dword ptr [ebp - 4]
loc_105f2819:
    xor ecx, ebp
loc_105f281b:
    pop esi
loc_105f281c:
    call CheckCookie
loc_105f2821:
    mov esp, ebp
loc_105f2823:
    pop ebp
loc_105f2824:
    ret 
FilterPlanar ENDP
END
