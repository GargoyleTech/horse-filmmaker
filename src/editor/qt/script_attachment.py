# Attachment DAGs have a position channel and inherit the bone's orientation.
def _findAttachment(model, name):
    return call('findAttachment', model._check(), _scriptName(name))

def _attachmentPosition(model, name):
    return vs.Vector(*call('attachmentPosition', model._check(), _scriptName(name)))

def _attachmentHandle(attachmentName):
    anim = sfm.GetCurrentAnimationSet()
    model = getattr(anim, 'gameModel', None)
    if not model:
        return None
    name = _scriptName(attachmentName)
    result = call('attachmentHandle', model._check(), name, anim._check())
    if not result:
        return None
    dag, control = map(decode, result)
    _newHandles.append((anim, dag, control))
    if anim.rootControlGroup:
        _placed[control] = anim.rootControlGroup
    return dag

def _attachmentInGroup(attachmentName, group):
    dag = _attachmentHandle(attachmentName)
    if dag and group:
        sfmUtils.AddDagControlsToGroup(group, dag)
    return dag

Element.FindAttachment = _findAttachment
Element.ComputeAttachmentPosition = _attachmentPosition
sfm.CreateAttachmentHandle = _attachmentHandle
sfmUtils.CreateAttachmentHandleInGroup = _attachmentInGroup
