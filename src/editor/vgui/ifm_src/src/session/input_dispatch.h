#pragma once

namespace ifm_input {

// These fields belong to the IToolSystem subobject in stock. The caller owns
// live state, including changes made by SetMode and the UI callbacks.
struct ToolState {
    bool gameInput;           // +0x30
    bool fullscreen;          // +0x31
    bool active;              // +0x32
    bool allowF11ModeChange;  // +0x360

    bool IsGameInputEnabled() const { return gameInput || !active; }
};

struct DocumentState {
    bool flag478;
    bool flag479;
    int state47c;
    int entityStates[5];      // +0x480 through +0x490

    bool HasRecordingState() const;
};

// Private reconstruction interface, independent of Source's binary vtables.
class Services {
public:
    virtual bool HasAppModalSurface() = 0;
    virtual void ReleaseMouseCapture() = 0;
    virtual void SetMode(bool gameInput, bool fullscreen) = 0;
    virtual bool IsGamePaused() = 0;
    virtual const DocumentState* GetDocumentState() = 0;
    virtual void FinishRecording() = 0;      // 0x102b5a80
    virtual void ClearDocumentFlags() = 0;   // 0x102b5fa0, includes notifications
    virtual void ToggleConsole() = 0;        // 0x1009d060
protected:
    ~Services() = default;
};

bool TrapKey(const ToolState& tool, Services& services, int key, bool down);

} // namespace ifm_input
