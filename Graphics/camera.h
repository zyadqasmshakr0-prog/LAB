#pragma once
#include "../Libraries/raylib/raylib.h"

class WorkspaceCamera {
public:
    Camera2D camera;
    Camera2D GetCamera() const { return camera; }
    WorkspaceCamera(int screenWidth, int screenHeight);

    void Update(bool canInteract = true);
    void Reset(int screenWidth, int screenHeight);
    void Begin();
    void End();
};