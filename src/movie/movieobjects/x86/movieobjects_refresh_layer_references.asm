.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@HH@@QAEXH@Z:NEAR
EXTERN ?GetHandle@CDmElement@@QBE?AW4DmElementHandle_t@@XZ:NEAR
EXTERN ?Ref@CDmeElementRefHelper@@IAEXW4DmElementHandle_t@@W4HandleType_t@@@Z:NEAR
EXTERN ?Unref@CDmeElementRefHelper@@IAEXW4DmElementHandle_t@@W4HandleType_t@@@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN ?g_pDataModel@@3PAVIDataModel@@A:DWORD
EXTERN ?m_classType@CDmElement@@0VCUtlSymbolLarge@@A:DWORD
EXTERN ?m_classType@CDmeLogLayer@@0VCUtlSymbolLarge@@A:DWORD
.code
PUBLIC movieobjects_refresh_layer_references
movieobjects_refresh_layer_references PROC
L574040:
    push ebp
L574041:
    mov ebp, esp
L574043:
    sub esp, 014h
L574046:
    push ebx
L574047:
    push esi
L574048:
    mov esi, ecx
L57404a:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L574050:
    mov eax, dword ptr [ecx]
L574052:
    mov edx, dword ptr [eax + 0f4h]
L574058:
    push edi
L574059:
    mov dword ptr [ebp - 8], esi
L57405c:
    call edx
L57405e:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L574064:
    mov byte ptr [ebp - 010h], al
L574067:
    mov eax, dword ptr [ecx]
L574069:
    mov edx, dword ptr [eax + 0f0h]
L57406f:
    push 0
L574071:
    call edx
L574073:
    mov eax, dword ptr [esi + 020h]
L574076:
    cmp eax, dword ptr [esi + 024h]
L574079:
    jge near ptr L574288
L57407f:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L574085:
    mov edx, dword ptr [ecx]
L574087:
    mov eax, dword ptr [esi + 014h]
L57408a:
    mov edx, dword ptr [edx + 048h]
L57408d:
    push eax
L57408e:
    call edx
L574090:
    mov ecx, dword ptr [esi + 020h]
L574093:
    test ecx, ecx
L574095:
    js short L5740e4
L574097:
    cmp ecx, dword ptr [eax + 068h]
L57409a:
    jge short L5740e4
L57409c:
    mov eax, dword ptr [eax + 05ch]
L57409f:
    mov eax, dword ptr [eax + ecx*4]
L5740a2:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L5740a8:
    mov edx, dword ptr [ecx]
L5740aa:
    push eax
L5740ab:
    mov eax, dword ptr [edx + 048h]
L5740ae:
    call eax
L5740b0:
    mov esi, eax
L5740b2:
    test esi, esi
L5740b4:
    je short L5740e1
L5740b6:
    push ecx
L5740b7:
    mov ecx, dword ptr [?m_classType@CDmeLogLayer@@0VCUtlSymbolLarge@@A]
L5740bd:
    mov eax, esp
L5740bf:
    mov dword ptr [eax], ecx
L5740c1:
    mov edx, dword ptr [esi]
L5740c3:
    mov eax, dword ptr [edx + 010h]
L5740c6:
    mov ecx, esi
L5740c8:
    call eax
L5740ca:
    test al, al
L5740cc:
    je short L5740e1
L5740ce:
    mov edx, dword ptr [esi]
L5740d0:
    mov eax, dword ptr [edx + 068h]
L5740d3:
    mov ecx, esi
L5740d5:
    call eax
L5740d7:
    mov ecx, dword ptr [ebp - 8]
L5740da:
    mov dword ptr [ecx + 03ch], eax
L5740dd:
    mov esi, ecx
L5740df:
    jmp short L5740e4
L5740e1:
    mov esi, dword ptr [ebp - 8]
L5740e4:
    mov edi, dword ptr [esi + 020h]
L5740e7:
    inc edi
L5740e8:
    mov dword ptr [ebp - 0ch], edi
L5740eb:
    cmp edi, dword ptr [esi + 024h]
L5740ee:
    jge near ptr L574288
L5740f4:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L5740fa:
    lea ebx, [esi + 028h]
L5740fd:
    jmp short L574102
L5740ff:
    nop 
L574100:
    mov esi, eax
L574102:
    mov edx, dword ptr [ecx]
L574104:
    mov eax, dword ptr [esi + 014h]
L574107:
    mov edx, dword ptr [edx + 048h]
L57410a:
    push eax
L57410b:
    call edx
L57410d:
    test edi, edi
L57410f:
    js short L57414e
L574111:
    cmp edi, dword ptr [eax + 068h]
L574114:
    jge short L57414e
L574116:
    mov eax, dword ptr [eax + 05ch]
L574119:
    mov eax, dword ptr [eax + edi*4]
L57411c:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L574122:
    mov edx, dword ptr [ecx]
L574124:
    push eax
L574125:
    mov eax, dword ptr [edx + 048h]
L574128:
    call eax
L57412a:
    mov esi, eax
L57412c:
    test esi, esi
L57412e:
    je short L574148
L574130:
    push ecx
L574131:
    mov ecx, dword ptr [?m_classType@CDmeLogLayer@@0VCUtlSymbolLarge@@A]
L574137:
    mov eax, esp
L574139:
    mov dword ptr [eax], ecx
L57413b:
    mov edx, dword ptr [esi]
L57413d:
    mov eax, dword ptr [edx + 010h]
L574140:
    mov ecx, esi
L574142:
    call eax
L574144:
    test al, al
L574146:
    jne short L57414a
L574148:
    xor esi, esi
L57414a:
    mov ecx, esi
L57414c:
    jmp short L574150
L57414e:
    xor ecx, ecx
L574150:
    call ?GetHandle@CDmElement@@QBE?AW4DmElementHandle_t@@XZ
L574155:
    mov esi, eax
L574157:
    mov dword ptr [ebp - 4], 0ffffffffh
L57415e:
    cmp esi, -1
L574161:
    je short L5741b1
L574163:
    push 2
L574165:
    push -1
L574167:
    lea ecx, [ebp - 4]
L57416a:
    call ?Unref@CDmeElementRefHelper@@IAEXW4DmElementHandle_t@@W4HandleType_t@@@Z
L57416f:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L574175:
    mov dword ptr [ebp - 4], esi
L574178:
    mov edx, dword ptr [ecx]
L57417a:
    mov eax, dword ptr [edx + 048h]
L57417d:
    push esi
L57417e:
    call eax
L574180:
    test eax, eax
L574182:
    je short L5741a3
L574184:
    mov edx, dword ptr [?m_classType@CDmElement@@0VCUtlSymbolLarge@@A]
L57418a:
    push ecx
L57418b:
    mov ecx, esp
L57418d:
    mov dword ptr [ecx], edx
L57418f:
    mov edx, dword ptr [eax]
L574191:
    mov ecx, eax
L574193:
    mov eax, dword ptr [edx + 010h]
L574196:
    call eax
L574198:
    test al, al
L57419a:
    jne short L5741a3
L57419c:
    mov dword ptr [ebp - 4], 0ffffffffh
L5741a3:
    mov ecx, dword ptr [ebp - 4]
L5741a6:
    push 2
L5741a8:
    push ecx
L5741a9:
    lea ecx, [ebp - 4]
L5741ac:
    call ?Ref@CDmeElementRefHelper@@IAEXW4DmElementHandle_t@@W4HandleType_t@@@Z
L5741b1:
    mov esi, dword ptr [ebx + 0ch]
L5741b4:
    mov eax, dword ptr [ebx + 4]
L5741b7:
    lea edx, [esi + 1]
L5741ba:
    cmp edx, eax
L5741bc:
    jle short L5741cb
L5741be:
    mov ecx, esi
L5741c0:
    sub ecx, eax
L5741c2:
    inc ecx
L5741c3:
    push ecx
L5741c4:
    mov ecx, ebx
L5741c6:
    call ?Grow@?$CUtlMemory@HH@@QAEXH@Z
L5741cb:
    inc dword ptr [ebx + 0ch]
L5741ce:
    mov eax, dword ptr [ebx + 0ch]
L5741d1:
    mov ecx, dword ptr [ebx]
L5741d3:
    sub eax, esi
L5741d5:
    dec eax
L5741d6:
    mov dword ptr [ebx + 010h], ecx
L5741d9:
    test eax, eax
L5741db:
    jle short L5741f5
L5741dd:
    lea edx, [eax*4]
L5741e4:
    lea ecx, [ecx + esi*4]
L5741e7:
    push edx
L5741e8:
    push ecx
L5741e9:
    add ecx, 4
L5741ec:
    push ecx
L5741ed:
    call ?_V_memmove@@YAXPAXPBXH@Z
L5741f2:
    add esp, 0ch
L5741f5:
    mov eax, dword ptr [ebx]
L5741f7:
    lea esi, [eax + esi*4]
L5741fa:
    test esi, esi
L5741fc:
    je short L574258
L5741fe:
    mov dword ptr [esi], 0ffffffffh
L574204:
    mov edi, dword ptr [ebp - 4]
L574207:
    cmp edi, -1
L57420a:
    je short L574255
L57420c:
    push 2
L57420e:
    push -1
L574210:
    mov ecx, esi
L574212:
    call ?Unref@CDmeElementRefHelper@@IAEXW4DmElementHandle_t@@W4HandleType_t@@@Z
L574217:
    mov dword ptr [esi], edi
L574219:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L57421f:
    mov edx, dword ptr [ecx]
L574221:
    mov eax, dword ptr [edx + 048h]
L574224:
    push edi
L574225:
    call eax
L574227:
    test eax, eax
L574229:
    je short L574249
L57422b:
    mov edx, dword ptr [?m_classType@CDmElement@@0VCUtlSymbolLarge@@A]
L574231:
    push ecx
L574232:
    mov ecx, esp
L574234:
    mov dword ptr [ecx], edx
L574236:
    mov edx, dword ptr [eax]
L574238:
    mov ecx, eax
L57423a:
    mov eax, dword ptr [edx + 010h]
L57423d:
    call eax
L57423f:
    test al, al
L574241:
    jne short L574249
L574243:
    mov dword ptr [esi], 0ffffffffh
L574249:
    mov ecx, dword ptr [esi]
L57424b:
    push 2
L57424d:
    push ecx
L57424e:
    mov ecx, esi
L574250:
    call ?Ref@CDmeElementRefHelper@@IAEXW4DmElementHandle_t@@W4HandleType_t@@@Z
L574255:
    mov edi, dword ptr [ebp - 0ch]
L574258:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L57425e:
    test ecx, ecx
L574260:
    je short L574276
L574262:
    mov edx, dword ptr [ebp - 4]
L574265:
    push 2
L574267:
    push edx
L574268:
    lea ecx, [ebp - 4]
L57426b:
    call ?Unref@CDmeElementRefHelper@@IAEXW4DmElementHandle_t@@W4HandleType_t@@@Z
L574270:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L574276:
    mov eax, dword ptr [ebp - 8]
L574279:
    inc edi
L57427a:
    mov dword ptr [ebp - 0ch], edi
L57427d:
    cmp edi, dword ptr [eax + 024h]
L574280:
    jl near ptr L574100
L574286:
    jmp short L57428e
L574288:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
L57428e:
    mov edx, dword ptr [ecx]
L574290:
    mov eax, dword ptr [ebp - 010h]
L574293:
    mov edx, dword ptr [edx + 0f0h]
L574299:
    push eax
L57429a:
    call edx
L57429c:
    pop edi
L57429d:
    pop esi
L57429e:
    pop ebx
L57429f:
    mov esp, ebp
L5742a1:
    pop ebp
L5742a2:
    ret 
movieobjects_refresh_layer_references ENDP
END
