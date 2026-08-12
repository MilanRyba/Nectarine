#pragma once

class Device;
class Texture;

class SwapChain : public RefTarget<SwapChain>
{
public:
	SwapChain(Device* inDevice, uint32_t inNumFrames, HWND inWindowHandle);
	~SwapChain();

	void Resize(uint32_t inWidth, uint32_t inHeight);

	void Present();

	Texture* GetCurrentBackBuffer() const { return mBackBuffers[mCurrentBackBufferIdx]; }

	static const DXGI_FORMAT cBackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

private:
	void RecreateSwapChain();
	void ReleaseBackBuffers();

	Device* mDevice;
	ComPtr<IDXGISwapChain4> mSwapChain;
	std::vector<Ref<Texture>> mBackBuffers;
	uint32_t mWidth;
	uint32_t mHeight;
	uint32_t mNumFrames;
	uint32_t mCurrentBackBufferIdx;
	HWND mhWnd;
};