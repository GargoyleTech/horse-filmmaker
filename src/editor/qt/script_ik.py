# A two-bone IK writes the first two joints. End orientation, when requested
# by BuildArmLeg, is a separate operator with an independently keyed weight.
def _ikConstraint(*nodes, **options):
    name = _scriptName(options.pop('name', ''))
    group = options.pop('group', '') or ''
    groupId = ''
    if isinstance(group, Element) and group.GetTypeString() == 'DmeControlGroup':
        groupId, group = group._check(), ''
    controls = bool(options.pop('controls', True))
    maintain = bool(options.pop('mo', options.pop('maintainOffset', False)))
    pole = options.pop('pvTarget', None)
    axis = _xyz(options.pop('poleVector', (0., 1., 0.)))
    if options:
        raise TypeError('Unknown IKConstraint option: ' + ', '.join(options))
    dags = [_dagFromTarget(node) for node in nodes] if nodes else selectedDags
    if len(dags) != 3:
        raise ValueError('Select an IK goal, start joint and end joint')
    goal, start, end = dags
    mid = end.GetParent()
    if not mid or mid.GetParent() != start:
        raise ValueError('The IK chain must contain exactly two bones')
    return decode(call('ikConstraint', _activeSet._check() if _activeSet else '', name,
                       _scriptName(group), groupId, controls, maintain,
                       _dagFromTarget(pole)._check() if pole is not None else '',
                       float(axis[0]), float(axis[1]), float(axis[2]),
                       goal._check(), start._check(), mid._check(), end._check()))

def _buildArmLeg(rigPVTarget, rigEndTarget, bipStart, bipEnd, constrainEnd, group=None):
    pole, goal, start, end = map(_dagFromTarget, (rigPVTarget, rigEndTarget, bipStart, bipEnd))
    sfm.IKConstraint(goal, start, end, pvTarget=pole, mo=True, group=group)
    if constrainEnd:
        sfm.OrientConstraint(goal, end, mo=True, group=group or '')

sfm.IKConstraint = _ikConstraint
sfmUtils.BuildArmLeg = _buildArmLeg
