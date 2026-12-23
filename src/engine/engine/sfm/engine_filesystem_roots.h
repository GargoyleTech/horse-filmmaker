#pragma once

class IFileSystem;

// Apply only the PC tool-root portion of SFM's FileSystem_LoadSearchPaths.
// gameRoot/contentRoot are the raw getenv results: a null pointer is absent;
// an empty string is present, as in the stock branch. Call after GAME and MOD
// are populated and after addons are updated. Returns false on an invalid
// filesystem pointer or invalid search-path buffer length.
bool SfmAddToolSearchRoots(IFileSystem *filesystem,
                           const char *gameRoot, const char *contentRoot);
