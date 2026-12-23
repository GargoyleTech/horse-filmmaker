#pragma once

#include "filesystem.h"

// Isolated, borrowed stock filesystem facade. The stock object must outlive this
// facade and every open handle/buffer using it. Destroy only through this API.
class IfmFilesystemBridge;
IfmFilesystemBridge* CreateIfmFilesystemBridge(void* stockPrimary, void* stockBase);
IFileSystem* IfmFilesystemBridgeInterface(IfmFilesystemBridge* bridge);
void DestroyIfmFilesystemBridge(IfmFilesystemBridge* bridge);
