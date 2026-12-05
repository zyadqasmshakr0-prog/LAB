#include "camera.h"
#include <cmath>

WorkspaceCamera::WorkspaceCamera(int sw, int sh) { Reset(sw, sh); }

void WorkspaceCamera::Reset(int sw, int sh) {
    camera.target = { 0.0f, 0.0f };
    camera.offset = { sw * 0.5f, sh * 0.5f };
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;
}

void WorkspaceCamera::Update(bool canInteract) {
    if (!canInteract) return;

    // دعم اللمس بإصبعين للهواتف (تحريك وتكبير/تصغير)
    static bool wasTwoFinger = false;
    static float prevPinchDist = 0.0f;
    static Vector2 prevMid = {0, 0};
    int tc = GetTouchPointCount();
    if (tc >= 2) {
        Vector2 t0 = GetTouchPosition(0), t1 = GetTouchPosition(1);
        Vector2 mid = {(t0.x + t1.x) * 0.5f, (t0.y + t1.y) * 0.5f};
        float dist = std::hypot(t1.x - t0.x, t1.y - t0.y);
        if (wasTwoFinger && prevPinchDist > 10.0f) {
            camera.target.x -= (mid.x - prevMid.x) / camera.zoom;
            camera.target.y -= (mid.y - prevMid.y) / camera.zoom;
            float scale = dist / prevPinchDist;
            Vector2 mw = GetScreenToWorld2D(mid, camera);
            camera.offset = mid; camera.target = mw;
            camera.zoom *= scale;
            if (camera.zoom < 0.35f) camera.zoom = 0.35f;
            if (camera.zoom > 3.5f)  camera.zoom = 3.5f;
        }
        wasTwoFinger = true; prevPinchDist = dist; prevMid = mid;
        return;
    }
    wasTwoFinger = false;

    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) ||
       (IsKeyDown(KEY_SPACE) && IsMouseButtonDown(MOUSE_BUTTON_LEFT))) {
        Vector2 d = GetMouseDelta();
        camera.target.x -= d.x / camera.zoom;
        camera.target.y -= d.y / camera.zoom;
    }
    float pan = 420.0f * GetFrameTime() / camera.zoom;
    if (IsKeyDown(KEY_UP))    camera.target.y -= pan;
    if (IsKeyDown(KEY_DOWN))  camera.target.y += pan;
    if (IsKeyDown(KEY_LEFT))  camera.target.x -= pan;
    if (IsKeyDown(KEY_RIGHT)) camera.target.x += pan;

    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        Vector2 mw = GetScreenToWorld2D(GetMousePosition(), camera);
        camera.offset = GetMousePosition(); camera.target = mw;
        camera.zoom += wheel * 0.12f;
        if (camera.zoom < 0.35f) camera.zoom = 0.35f;
        if (camera.zoom > 3.5f)  camera.zoom = 3.5f;
    }
}

void WorkspaceCamera::Begin() { BeginMode2D(camera); }
void WorkspaceCamera::End()   { EndMode2D(); }