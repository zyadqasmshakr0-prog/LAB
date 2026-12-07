#include "Core/Application.h"

int main(int argc, char* argv[])
{
    (void)argc; (void)argv;
    Application app(1200, 800, "SHST_GBT Simulator");
    app.Run();
    return 0;
}