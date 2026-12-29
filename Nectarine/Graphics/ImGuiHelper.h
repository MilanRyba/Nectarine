#pragma once

class Device;
class CommandContext;

namespace ImGuiHelper {

	void Initialize(HWND inWindowHandle, Device* inDevice);
	void Shutdown();

	void BeginFrame();
	void Render(CommandContext* inContext);

	// Helper to display a little (?) mark which shows a tooltip when hovered.
	// From ImGui code.
	void HelpMarker(const char* inDesc);

	void AddTooltip(const char* inDesc);

}