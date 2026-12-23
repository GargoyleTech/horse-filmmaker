#pragma once
// These are intentionally declarations only. The stock cache interface does not
// provide the later preload policy or readiness query. Supplying their semantics
// is a link-time requirement, not permission to dispatch donor-only cache slots.
struct studiohdr_t;
unsigned char *SfmModelInfoGetAnimBlockWithPolicy(const studiohdr_t *, int block, bool preload_if_missing);
bool SfmModelInfoHasAnimBlockBeenPreloaded(const studiohdr_t *, int block);
