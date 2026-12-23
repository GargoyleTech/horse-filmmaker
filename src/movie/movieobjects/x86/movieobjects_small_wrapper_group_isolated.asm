.686p
.model flat
option casemap:none
EXTERN CameraName:BYTE
EXTERN LightName:BYTE
EXTERN GameModelName:BYTE
EXTERN ParticleName:BYTE
EXTERN DagName:BYTE
EXTERN GetCamera:PROC
EXTERN GetLight:PROC
EXTERN GetGameModel:PROC
EXTERN GetDag:PROC
EXTERN FindRelevantA:PROC
EXTERN FindRelevantB:PROC
EXTERN SetIndices:PROC
.code
PUBLIC GetAnimSetTargetDag
GetAnimSetTargetDag PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,[ebp+8]
 test esi,esi
 jne short find_camera
 xor eax,eax
 pop esi
 pop ebp
 ret
find_camera:
 push OFFSET CameraName
 mov ecx,esi
 call GetCamera
 test eax,eax
 jne short find_done
 push OFFSET LightName
 mov ecx,esi
 call GetLight
 test eax,eax
 jne short find_done
 push OFFSET GameModelName
 mov ecx,esi
 call GetGameModel
 test eax,eax
 jne short find_done
 push OFFSET ParticleName
 mov ecx,esi
 call GetDag
 test eax,eax
 jne short find_done
 push OFFSET DagName
 mov ecx,esi
 call GetDag
find_done:
 pop esi
 pop ebp
 ret
GetAnimSetTargetDag ENDP
PUBLIC FindRelevantDags0
FindRelevantDags0 PROC
 push ebp
 mov ebp,esp
 pop ebp
 jmp FindRelevantA
FindRelevantDags0 ENDP
PUBLIC FindRelevantDags1
FindRelevantDags1 PROC
 push ebp
 mov ebp,esp
 pop ebp
 jmp FindRelevantB
FindRelevantDags1 ENDP
PUBLIC FaceSetIndices
FaceSetIndices PROC
 push ebp
 mov ebp,esp
 add ecx,5ch
 pop ebp
 jmp SetIndices
FaceSetIndices ENDP
PUBLIC CombinationIsStereo
CombinationIsStereo PROC
 mov al,[ecx+74h]
 ret
CombinationIsStereo ENDP
PUBLIC ChannelLayerIsVisible
ChannelLayerIsVisible PROC
 mov al,[ecx]
 ret
ChannelLayerIsVisible ENDP
PUBLIC ConnectionGetInputAttribute
ConnectionGetInputAttribute PROC
 mov eax,[ecx+6ch]
 ret
ConnectionGetInputAttribute ENDP
END
