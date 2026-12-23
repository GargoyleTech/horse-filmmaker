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
PUBLIC FilterDistancePath
FilterDistancePath PROC
loc_105f26e0:
    push ebp
loc_105f26e1:
    mov ebp, esp
loc_105f26e3:
    sub esp, 09ch
loc_105f26e9:
    mov eax, dword ptr [SecurityCookie]
loc_105f26ee:
    xor eax, ebp
loc_105f26f0:
    mov dword ptr [ebp - 4], eax
loc_105f26f3:
    push esi
loc_105f26f4:
    lea ecx, [ebp - 054h]
loc_105f26f7:
    mov dword ptr [ebp - 09ch], OFFSET BaseVtable
loc_105f2701:
    call StringCtor
loc_105f2706:
    lea ecx, [ebp - 09ch]
loc_105f270c:
    mov dword ptr [ebp - 09ch], OFFSET ClassVtable
loc_105f2716:
    call GetFilter
loc_105f271b:
    cmp dword ptr [ebp - 04ch], 0
loc_105f271f:
    mov esi, eax
loc_105f2721:
    mov dword ptr [ebp - 09ch], OFFSET BaseVtable
loc_105f272b:
    jl loc_105f2746
loc_105f272d:
    mov eax, dword ptr [ebp - 054h]
loc_105f2730:
    test eax, eax
loc_105f2732:
    je loc_105f2744
loc_105f2734:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f273a:
    mov ecx, dword ptr [ecx]
loc_105f273c:
    mov edx, dword ptr [ecx]
loc_105f273e:
    push eax
loc_105f273f:
    mov eax, dword ptr [edx + 014h]
loc_105f2742:
    call eax
loc_105f2744:
    mov eax, esi
loc_105f2746:
    mov ecx, dword ptr [ebp - 4]
loc_105f2749:
    xor ecx, ebp
loc_105f274b:
    pop esi
loc_105f274c:
    call CheckCookie
loc_105f2751:
    mov esp, ebp
loc_105f2753:
    pop ebp
loc_105f2754:
    ret 
FilterDistancePath ENDP
END

