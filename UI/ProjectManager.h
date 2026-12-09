#pragma once
#include "../Libraries/raylib/raylib.h"
#include "../Simulation/CircuitSnapshot.h"
#include <string>
#include <vector>

struct SavedProjectInfo {
    std::string name;
    int compCount = 0;
    int wireCount = 0;
};

class ProjectManager {
public:
    bool isOpen = false;
    std::string saveNameInput = "MyCircuit1";
    std::string statusBanner = "";
    float statusTimer = 0.0f;

    // النتيجة الراجعة لـ Application بعد التفاعل
    bool requestSave = false;
    std::string requestLoadName = "";

    static std::string GetStorageDir();
    static bool SaveSnapshotToFile(const std::string& name, const CircuitSnapshot& snap);
    static bool LoadSnapshotFromFile(const std::string& name, CircuitSnapshot& outSnap);
    static bool DeleteProjectFile(const std::string& name);

    void Open();
    void Close();
    void RefreshList();
    bool Update(int sw, int sh);
    void Draw(int sw, int sh);

private:
    std::vector<SavedProjectInfo> entries;
    float scrollY = 0.0f;
    bool swiping = false, didSwipe = false;
    float lastTouchY = 0.0f;
    Vector2 downPos = {0,0};
};