#include "camera.h"
#include <cmath>

WorkspaceCamera::WorkspaceCamera(int sw, int sh) { Reset(sw, sh); }
void WorkspaceCamera::Reset(int sw, int sh) {
    camera.target = {0,0}; camera.offset = {sw*0.5f, sh*0.5f}; camera.rotation = 0; camera.zoom = 1.0f;
}
void WorkspaceCamera::Update(bool canInteract, bool singleFingerPan) {
    static bool wasTwo = false, wasPanning = false;
    static float prevDist = 0;
    static Vector2 prevMid = {0,0}, prevPanPos = {0,0};

    if (!canInteract) { wasTwo = wasPanning = false; return; }

    int tc = GetTouchPointCount();
    if (tc >= 2) {
        wasPanning = false;
        Vector2 t0 = GetTouchPosition(0), t1 = GetTouchPosition(1);
        Vector2 mid = {(t0.x+t1.x)*0.5f, (t0.y+t1.y)*0.5f};
        float dist = std::hypot(t1.x-t0.x, t1.y-t0.y);
        if (wasTwo && prevDist > 10.0f) {
            camera.target.x -= (mid.x - prevMid.x) / camera.zoom;
            camera.target.y -= (mid.y - prevMid.y) / camera.zoom;
            Vector2 mw = GetScreenToWorld2D(mid, camera);
            camera.offset = mid; camera.target = mw;
            camera.zoom = std::fmax(0.30f, std::fmin(3.5f, camera.zoom * (dist / prevDist)));
        }
        wasTwo = true; prevDist = dist; prevMid = mid; return;
    }
    wasTwo = false;

    bool wantPan = (singleFingerPan && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) ||
                   IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) ||
                   (IsKeyDown(KEY_SPACE) && IsMouseButtonDown(MOUSE_BUTTON_LEFT));

    if (wantPan) {
        Vector2 cur = GetMousePosition();
        if (wasPanning) {
            float dx = cur.x - prevPanPos.x, dy = cur.y - prevPanPos.y;
            if (std::hypot(dx, dy) < 180.0f) {
                camera.target.x -= dx / camera.zoom;
                camera.target.y -= dy / camera.zoom;
            }
        }
        prevPanPos = cur;
        wasPanning = true;
    } else {
        wasPanning = false;
    }

    float pan = 420.0f * GetFrameTime() / camera.zoom;
    if (IsKeyDown(KEY_UP))    camera.target.y -= pan;
    if (IsKeyDown(KEY_DOWN))  camera.target.y += pan;
    if (IsKeyDown(KEY_LEFT))  camera.target.x -= pan;
    if (IsKeyDown(KEY_RIGHT)) camera.target.x += pan;

    float w = GetMouseWheelMove();
    if (w != 0.0f) {
        Vector2 mw = GetScreenToWorld2D(GetMousePosition(), camera);
        camera.offset = GetMousePosition(); camera.target = mw;
        camera.zoom = std::fmax(0.30f, std::fmin(3.5f, camera.zoom + w * 0.12f));
    }
}
void WorkspaceCamera::Begin() { BeginMode2D(camera); }
void WorkspaceCamera::End()   { EndMode2D(); }