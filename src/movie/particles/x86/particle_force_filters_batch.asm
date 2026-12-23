.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN BaseVtable:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN StringCtor:NEAR
EXTERN GetFilter:NEAR
EXTERN CheckCookie:NEAR
EXTERN Vtable_5f7220:DWORD
EXTERN Vtable_5f72f0:DWORD
EXTERN Vtable_5f73c0:DWORD
EXTERN Vtable_5f7490:DWORD
EXTERN Vtable_5f7560:DWORD
EXTERN Vtable_5f7630:DWORD
EXTERN Vtable_5f7700:DWORD
.code
PUBLIC FilterRandomForce
FilterRandomForce PROC
loc_105f7220:
    push ebp
loc_105f7221:
    mov ebp, esp
loc_105f7223:
    sub esp, 088h
loc_105f7229:
    mov eax, dword ptr [SecurityCookie]
loc_105f722e:
    xor eax, ebp
loc_105f7230:
    mov dword ptr [ebp - 4], eax
loc_105f7233:
    push esi
loc_105f7234:
    lea ecx, [ebp - 040h]
loc_105f7237:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_105f7241:
    call StringCtor
loc_105f7246:
    lea ecx, [ebp - 088h]
loc_105f724c:
    mov dword ptr [ebp - 088h], OFFSET Vtable_5f7220
loc_105f7256:
    call GetFilter
loc_105f725b:
    cmp dword ptr [ebp - 038h], 0
loc_105f725f:
    mov esi, eax
loc_105f7261:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_105f726b:
    jl loc_105f7286
loc_105f726d:
    mov eax, dword ptr [ebp - 040h]
loc_105f7270:
    test eax, eax
loc_105f7272:
    je loc_105f7284
loc_105f7274:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f727a:
    mov ecx, dword ptr [ecx]
loc_105f727c:
    mov edx, dword ptr [ecx]
loc_105f727e:
    push eax
loc_105f727f:
    mov eax, dword ptr [edx + 014h]
loc_105f7282:
    call eax
loc_105f7284:
    mov eax, esi
loc_105f7286:
    mov ecx, dword ptr [ebp - 4]
loc_105f7289:
    xor ecx, ebp
loc_105f728b:
    pop esi
loc_105f728c:
    call CheckCookie
loc_105f7291:
    mov esp, ebp
loc_105f7293:
    pop ebp
loc_105f7294:
    ret 
FilterRandomForce ENDP
PUBLIC FilterParentVortices
FilterParentVortices PROC
loc_105f72f0:
    push ebp
loc_105f72f1:
    mov ebp, esp
loc_105f72f3:
    sub esp, 084h
loc_105f72f9:
    mov eax, dword ptr [SecurityCookie]
loc_105f72fe:
    xor eax, ebp
loc_105f7300:
    mov dword ptr [ebp - 4], eax
loc_105f7303:
    push esi
loc_105f7304:
    lea ecx, [ebp - 03ch]
loc_105f7307:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_105f7311:
    call StringCtor
loc_105f7316:
    lea ecx, [ebp - 084h]
loc_105f731c:
    mov dword ptr [ebp - 084h], OFFSET Vtable_5f72f0
loc_105f7326:
    call GetFilter
loc_105f732b:
    cmp dword ptr [ebp - 034h], 0
loc_105f732f:
    mov esi, eax
loc_105f7331:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_105f733b:
    jl loc_105f7356
loc_105f733d:
    mov eax, dword ptr [ebp - 03ch]
loc_105f7340:
    test eax, eax
loc_105f7342:
    je loc_105f7354
loc_105f7344:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f734a:
    mov ecx, dword ptr [ecx]
loc_105f734c:
    mov edx, dword ptr [ecx]
loc_105f734e:
    push eax
loc_105f734f:
    mov eax, dword ptr [edx + 014h]
loc_105f7352:
    call eax
loc_105f7354:
    mov eax, esi
loc_105f7356:
    mov ecx, dword ptr [ebp - 4]
loc_105f7359:
    xor ecx, ebp
loc_105f735b:
    pop esi
loc_105f735c:
    call CheckCookie
loc_105f7361:
    mov esp, ebp
loc_105f7363:
    pop ebp
loc_105f7364:
    ret 
FilterParentVortices ENDP
PUBLIC FilterTwistAxis
FilterTwistAxis PROC
loc_105f73c0:
    push ebp
loc_105f73c1:
    mov ebp, esp
loc_105f73c3:
    sub esp, 088h
loc_105f73c9:
    mov eax, dword ptr [SecurityCookie]
loc_105f73ce:
    xor eax, ebp
loc_105f73d0:
    mov dword ptr [ebp - 4], eax
loc_105f73d3:
    push esi
loc_105f73d4:
    lea ecx, [ebp - 040h]
loc_105f73d7:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_105f73e1:
    call StringCtor
loc_105f73e6:
    lea ecx, [ebp - 088h]
loc_105f73ec:
    mov dword ptr [ebp - 088h], OFFSET Vtable_5f73c0
loc_105f73f6:
    call GetFilter
loc_105f73fb:
    cmp dword ptr [ebp - 038h], 0
loc_105f73ff:
    mov esi, eax
loc_105f7401:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_105f740b:
    jl loc_105f7426
loc_105f740d:
    mov eax, dword ptr [ebp - 040h]
loc_105f7410:
    test eax, eax
loc_105f7412:
    je loc_105f7424
loc_105f7414:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f741a:
    mov ecx, dword ptr [ecx]
loc_105f741c:
    mov edx, dword ptr [ecx]
loc_105f741e:
    push eax
loc_105f741f:
    mov eax, dword ptr [edx + 014h]
loc_105f7422:
    call eax
loc_105f7424:
    mov eax, esi
loc_105f7426:
    mov ecx, dword ptr [ebp - 4]
loc_105f7429:
    xor ecx, ebp
loc_105f742b:
    pop esi
loc_105f742c:
    call CheckCookie
loc_105f7431:
    mov esp, ebp
loc_105f7433:
    pop ebp
loc_105f7434:
    ret 
FilterTwistAxis ENDP
PUBLIC FilterAttractCP
FilterAttractCP PROC
loc_105f7490:
    push ebp
loc_105f7491:
    mov ebp, esp
loc_105f7493:
    sub esp, 094h
loc_105f7499:
    mov eax, dword ptr [SecurityCookie]
loc_105f749e:
    xor eax, ebp
loc_105f74a0:
    mov dword ptr [ebp - 4], eax
loc_105f74a3:
    push esi
loc_105f74a4:
    lea ecx, [ebp - 04ch]
loc_105f74a7:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_105f74b1:
    call StringCtor
loc_105f74b6:
    lea ecx, [ebp - 094h]
loc_105f74bc:
    mov dword ptr [ebp - 094h], OFFSET Vtable_5f7490
loc_105f74c6:
    call GetFilter
loc_105f74cb:
    cmp dword ptr [ebp - 044h], 0
loc_105f74cf:
    mov esi, eax
loc_105f74d1:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_105f74db:
    jl loc_105f74f6
loc_105f74dd:
    mov eax, dword ptr [ebp - 04ch]
loc_105f74e0:
    test eax, eax
loc_105f74e2:
    je loc_105f74f4
loc_105f74e4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f74ea:
    mov ecx, dword ptr [ecx]
loc_105f74ec:
    mov edx, dword ptr [ecx]
loc_105f74ee:
    push eax
loc_105f74ef:
    mov eax, dword ptr [edx + 014h]
loc_105f74f2:
    call eax
loc_105f74f4:
    mov eax, esi
loc_105f74f6:
    mov ecx, dword ptr [ebp - 4]
loc_105f74f9:
    xor ecx, ebp
loc_105f74fb:
    pop esi
loc_105f74fc:
    call CheckCookie
loc_105f7501:
    mov esp, ebp
loc_105f7503:
    pop ebp
loc_105f7504:
    ret 
FilterAttractCP ENDP
PUBLIC FilterForcePlane
FilterForcePlane PROC
loc_105f7560:
    push ebp
loc_105f7561:
    mov ebp, esp
loc_105f7563:
    sub esp, 0a4h
loc_105f7569:
    mov eax, dword ptr [SecurityCookie]
loc_105f756e:
    xor eax, ebp
loc_105f7570:
    mov dword ptr [ebp - 4], eax
loc_105f7573:
    push esi
loc_105f7574:
    lea ecx, [ebp - 05ch]
loc_105f7577:
    mov dword ptr [ebp - 0a4h], OFFSET BaseVtable
loc_105f7581:
    call StringCtor
loc_105f7586:
    lea ecx, [ebp - 0a4h]
loc_105f758c:
    mov dword ptr [ebp - 0a4h], OFFSET Vtable_5f7560
loc_105f7596:
    call GetFilter
loc_105f759b:
    cmp dword ptr [ebp - 054h], 0
loc_105f759f:
    mov esi, eax
loc_105f75a1:
    mov dword ptr [ebp - 0a4h], OFFSET BaseVtable
loc_105f75ab:
    jl loc_105f75c6
loc_105f75ad:
    mov eax, dword ptr [ebp - 05ch]
loc_105f75b0:
    test eax, eax
loc_105f75b2:
    je loc_105f75c4
loc_105f75b4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f75ba:
    mov ecx, dword ptr [ecx]
loc_105f75bc:
    mov edx, dword ptr [ecx]
loc_105f75be:
    push eax
loc_105f75bf:
    mov eax, dword ptr [edx + 014h]
loc_105f75c2:
    call eax
loc_105f75c4:
    mov eax, esi
loc_105f75c6:
    mov ecx, dword ptr [ebp - 4]
loc_105f75c9:
    xor ecx, ebp
loc_105f75cb:
    pop esi
loc_105f75cc:
    call CheckCookie
loc_105f75d1:
    mov esp, ebp
loc_105f75d3:
    pop ebp
loc_105f75d4:
    ret 
FilterForcePlane ENDP
PUBLIC FilterTimeForce
FilterTimeForce PROC
loc_105f7630:
    push ebp
loc_105f7631:
    mov ebp, esp
loc_105f7633:
    sub esp, 090h
loc_105f7639:
    mov eax, dword ptr [SecurityCookie]
loc_105f763e:
    xor eax, ebp
loc_105f7640:
    mov dword ptr [ebp - 4], eax
loc_105f7643:
    push esi
loc_105f7644:
    lea ecx, [ebp - 048h]
loc_105f7647:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105f7651:
    call StringCtor
loc_105f7656:
    lea ecx, [ebp - 090h]
loc_105f765c:
    mov dword ptr [ebp - 090h], OFFSET Vtable_5f7630
loc_105f7666:
    call GetFilter
loc_105f766b:
    cmp dword ptr [ebp - 040h], 0
loc_105f766f:
    mov esi, eax
loc_105f7671:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105f767b:
    jl loc_105f7696
loc_105f767d:
    mov eax, dword ptr [ebp - 048h]
loc_105f7680:
    test eax, eax
loc_105f7682:
    je loc_105f7694
loc_105f7684:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f768a:
    mov ecx, dword ptr [ecx]
loc_105f768c:
    mov edx, dword ptr [ecx]
loc_105f768e:
    push eax
loc_105f768f:
    mov eax, dword ptr [edx + 014h]
loc_105f7692:
    call eax
loc_105f7694:
    mov eax, esi
loc_105f7696:
    mov ecx, dword ptr [ebp - 4]
loc_105f7699:
    xor ecx, ebp
loc_105f769b:
    pop esi
loc_105f769c:
    call CheckCookie
loc_105f76a1:
    mov esp, ebp
loc_105f76a3:
    pop ebp
loc_105f76a4:
    ret 
FilterTimeForce ENDP
PUBLIC FilterTurbulence
FilterTurbulence PROC
loc_105f7700:
    push ebp
loc_105f7701:
    mov ebp, esp
loc_105f7703:
    sub esp, 0b0h
loc_105f7709:
    mov eax, dword ptr [SecurityCookie]
loc_105f770e:
    xor eax, ebp
loc_105f7710:
    mov dword ptr [ebp - 4], eax
loc_105f7713:
    push esi
loc_105f7714:
    lea ecx, [ebp - 068h]
loc_105f7717:
    mov dword ptr [ebp - 0b0h], OFFSET BaseVtable
loc_105f7721:
    call StringCtor
loc_105f7726:
    lea ecx, [ebp - 0b0h]
loc_105f772c:
    mov dword ptr [ebp - 0b0h], OFFSET Vtable_5f7700
loc_105f7736:
    call GetFilter
loc_105f773b:
    cmp dword ptr [ebp - 060h], 0
loc_105f773f:
    mov esi, eax
loc_105f7741:
    mov dword ptr [ebp - 0b0h], OFFSET BaseVtable
loc_105f774b:
    jl loc_105f7766
loc_105f774d:
    mov eax, dword ptr [ebp - 068h]
loc_105f7750:
    test eax, eax
loc_105f7752:
    je loc_105f7764
loc_105f7754:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f775a:
    mov ecx, dword ptr [ecx]
loc_105f775c:
    mov edx, dword ptr [ecx]
loc_105f775e:
    push eax
loc_105f775f:
    mov eax, dword ptr [edx + 014h]
loc_105f7762:
    call eax
loc_105f7764:
    mov eax, esi
loc_105f7766:
    mov ecx, dword ptr [ebp - 4]
loc_105f7769:
    xor ecx, ebp
loc_105f776b:
    pop esi
loc_105f776c:
    call CheckCookie
loc_105f7771:
    mov esp, ebp
loc_105f7773:
    pop ebp
loc_105f7774:
    ret 
FilterTurbulence ENDP
END
