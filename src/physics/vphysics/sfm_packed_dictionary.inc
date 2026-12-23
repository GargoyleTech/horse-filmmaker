// Generated from the locally installed stock vphysics.dll.
struct PackedField { const char *name; unsigned type, flags, offset, length; };
static const PackedField group_0[] = {
    {"index", 1u, 0u, 1548u, 4u},
    {"contents", 1u, 0u, 1552u, 4u},
    {"name", 4u, 0u, 0u, 512u},
    {"parent", 4u, 0u, 512u, 512u},
    {"mass", 2u, 0u, 1560u, 4u},
    {"surfaceprop", 4u, 0u, 1024u, 512u},
    {"massCenterOverride", 3u, 0u, 1536u, 12u},
    {"damping", 2u, 0u, 1568u, 4u},
    {"rotdamping", 2u, 0u, 1572u, 4u},
    {"drag", 2u, 0u, 1592u, 4u},
    {"rollingdrag", 2u, 1u, 0u, 0u},
    {"inertia", 2u, 0u, 1564u, 4u},
    {"rotInertiaLimit", 2u, 0u, 1576u, 4u},
    {"volume", 2u, 0u, 1588u, 4u},
};
static const PackedField group_1[] = {
    {"index", 1u, 0u, 0u, 4u},
    {"surfaceprop", 4u, 0u, 4u, 512u},
    {"damping", 2u, 0u, 544u, 4u},
    {"surfaceplane", 6u, 0u, 516u, 16u},
    {"currentvelocity", 3u, 0u, 532u, 12u},
    {"contents", 1u, 0u, 564u, 4u},
};
static const PackedField group_2[] = {
    {"parent", 1u, 0u, 120u, 4u},
    {"child", 1u, 0u, 124u, 4u},
    {"xmin", 2u, 0u, 128u, 4u},
    {"xmax", 2u, 0u, 132u, 4u},
    {"xfriction", 2u, 0u, 140u, 4u},
    {"ymin", 2u, 0u, 144u, 4u},
    {"ymax", 2u, 0u, 148u, 4u},
    {"yfriction", 2u, 0u, 156u, 4u},
    {"zmin", 2u, 0u, 160u, 4u},
    {"zmax", 2u, 0u, 164u, 4u},
    {"zfriction", 2u, 0u, 172u, 4u},
};
static const PackedField group_3[] = {
    {"animfrictionmin", 2u, 0u, 0u, 4u},
    {"animfrictionmax", 2u, 0u, 4u, 4u},
    {"animfrictiontimein", 2u, 0u, 8u, 4u},
    {"animfrictiontimeout", 2u, 0u, 12u, 4u},
    {"animfrictiontimehold", 2u, 0u, 16u, 4u},
};
static const PackedField group_4[] = {
    {"selfcollisions", 1u, 0u, 8u, 4u},
    {"collisionpair", 5u, 0u, 4u, 4u},
};
static const PackedField group_5[] = {
    {"index", 1u, 0u, 1548u, 4u},
    {"contents", 1u, 0u, 1552u, 4u},
    {"name", 4u, 0u, 0u, 512u},
    {"parent", 4u, 0u, 512u, 512u},
    {"mass", 2u, 0u, 1560u, 4u},
    {"surfaceprop", 4u, 0u, 1024u, 512u},
    {"massCenterOverride", 3u, 0u, 1536u, 12u},
    {"damping", 2u, 0u, 1568u, 4u},
    {"rotdamping", 2u, 0u, 1572u, 4u},
    {"drag", 2u, 0u, 1592u, 4u},
    {"rollingdrag", 2u, 1u, 0u, 0u},
    {"inertia", 2u, 0u, 1564u, 4u},
    {"rotInertiaLimit", 2u, 0u, 1576u, 4u},
    {"volume", 2u, 0u, 1588u, 4u},
};
struct PackedGroup { const char *name; const PackedField *fields; unsigned size; };
static const PackedGroup packedGroups[] = {
    {"solid", group_0, 14},
    {"fluid", group_1, 6},
    {"ragdollconstraint", group_2, 11},
    {"animatedfriction", group_3, 5},
    {"collisionrules", group_4, 2},
    {"staticsolid", group_5, 14},
};
