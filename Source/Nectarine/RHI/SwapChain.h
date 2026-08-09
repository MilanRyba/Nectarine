#pragma once

#include "DescriptorHeap.h"

class Device;

class SwapChain : public RefTarget<SwapChain>
{
public:
	SwapChain(Device* inDevice, uint32_t inNumFrames, HWND inWindowHandle);

	void Resize(uint32_t inWidth, uint32_t inHeight);

	void Present();

	ID3D12Resource* GetCurrentBackBuffer() const { return mBackBuffers[mCurrentBackBufferIdx].Get(); }
	D3D12_CPU_DESCRIPTOR_HANDLE GetCurrentBackBufferView() const { return mRenderTargetViews[mCurrentBackBufferIdx].CPUHandle; }

	static const DXGI_FORMAT cBackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

private:
	void RecreateSwapChain();

	Device* mDevice;
	ComPtr<IDXGISwapChain4> mSwapChain;
	std::vector<ComPtr<ID3D12Resource>> mBackBuffers;
	std::vector<DescriptorAllocation> mRenderTargetViews;
	uint32_t mWidth;
	uint32_t mHeight;
	uint32_t mNumFrames;
	uint32_t mCurrentBackBufferIdx;
	HWND mhWnd;
};