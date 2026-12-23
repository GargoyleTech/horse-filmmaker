#pragma once
// Internal filesystem_stdio adapter. No VFileSystem017 ABI changes.
struct TF2Asset;
TF2Asset *TF2OpenAsset(const char *name, const char *pathID);
int TF2AssetSize(const char *name, const char *pathID);
int TF2Length(const TF2Asset *asset);
bool TF2Okay(const TF2Asset *asset);
int TF2Read(TF2Asset *asset, void *out, int capacity, int bytes);
int TF2Seek(TF2Asset *asset, long long offset, int whence);
int TF2Tell(const TF2Asset *asset);
void TF2Close(TF2Asset *asset);
