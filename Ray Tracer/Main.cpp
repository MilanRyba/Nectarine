#include "Nectarine/Pch.h"
#include "Source/RayTracerApp.h"

int32_t APIENTRY WinMain([[maybe_unused]] HINSTANCE hInstance, [[maybe_unused]] HINSTANCE hPrevInstance, [[maybe_unused]] char* lpCmdLine, [[maybe_unused]] int32_t nCmdShow)
{
	RayTracerApp app;
	app.Run();
}
