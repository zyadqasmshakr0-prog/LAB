#pragma once
#include "../Libraries/raylib/raylib.h"
class WorkspaceCamera {
public:
    Camera2D camera;
    Camera2D GetCamera() const { return camera; }
    WorkspaceCamera(int sw, int sh);
    void Update(bool canInteract = true, bool singleFingerPan = false);
    void Reset(int sw, int sh);
    void Begin();
    void End();
};