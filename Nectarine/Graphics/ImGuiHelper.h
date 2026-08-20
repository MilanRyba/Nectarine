#pragma once

class Device;
class CommandContext;

namespace ImGuiHelper {

	void Initialize(HWND inWindowHandle, Device* inDevice);
	void Shutdown();

	void BeginFrame();
	void Render(CommandContext* inContext);

}