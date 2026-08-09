#pragma once

class Device;

namespace ImGuiHelper {

	void Initialize(HWND inWindowHandle, Device* inDevice);
	void Shutdown();

	void BeginFrame();
	void Render(ID3D12GraphicsCommandList* inCommandList);

}