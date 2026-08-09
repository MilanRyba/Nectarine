#include "Pch.h"
#include "SwapChain.h"
#include "Device.h"

SwapChain::SwapChain(Device* inDevice, uint32_t inNumFrames, HWND inWindowHandle)
    : mDevice(inDevice), mNumFrames(inNumFrames), mhWnd(inWindowHandle)
{
    RecreateSwapChain();
}

void SwapChain::Resize(uint32_t inWidth, uint32_t inHeight)
{
    if (mWidth != inWidth || mHeight != inHeight)
    {
        mWidth = inWidth;
        mHeight = inHeight;

        DescriptorHeap* rtv_heap = mDevice->GetRtvHeap();
        for (uint32_t i = 0; i < mNumFrames; i++)
        {
            rtv_heap->Free(mRenderTargetViews[i].Index);
            mBackBuffers[i].Reset();
        }

        FatalErrorIfFailed(mSwapChain->ResizeBuffers(mNumFrames, inWidth, inHeight, cBackBufferFormat, 0));

        mCurrentBackBufferIdx = mSwapChain->GetCurrentBackBufferIndex();

        for (uint32_t i = 0; i < mNumFrames; i++)
        {
            FatalErrorIfFailed(mSwapChain->GetBuffer(i, IID_PPV_ARGS(&mBackBuffers[i])));

            mRenderTargetViews[i] = rtv_heap->Allocate();
            mDevice->GetDevice()->CreateRenderTargetView(mBackBuffers[i].Get(), nullptr, mRenderTargetViews[i].CPUHandle);
        }
    }
}

void SwapChain::Present()
{
    FatalErrorIfFailed(mSwapChain->Present(0, 0));
    mCurrentBackBufferIdx = mSwapChain->GetCurrentBackBufferIndex();
}

void SwapChain::RecreateSwapChain()
{
    DXGI_SWAP_CHAIN_DESC1 desc = {};
    desc.Width = 0;
    desc.Height = 0;
    desc.Format = cBackBufferFormat;
    desc.BufferCount = mNumFrames;
    desc.Stereo = FALSE;
    desc.SampleDesc = { 1, 0 };
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    desc.Scaling = DXGI_SCALING_NONE;

    DXGI_SWAP_CHAIN_FULLSCREEN_DESC fs_desc = {};
    fs_desc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
    fs_desc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
    fs_desc.Windowed = true;

    mBackBuffers.clear();
    mBackBuffers.resize(mNumFrames);
    mRenderTargetViews.clear();
    mRenderTargetViews.resize(mNumFrames);
    mSwapChain.Reset();

    CommandQueue* graphics_queue = mDevice->GetGraphicsQueue();

    ComPtr<IDXGISwapChain1> swap_chain;
    FatalErrorIfFailed(mDevice->GetFactory()->CreateSwapChainForHwnd(
        graphics_queue->GetQueue(), mhWnd, &desc, &fs_desc, nullptr, &swap_chain));
    FatalErrorIfFailed(swap_chain.As(&mSwapChain));

    // Disable full screen transitions
    FatalErrorIfFailed(mDevice->GetFactory()->MakeWindowAssociation(mhWnd, DXGI_MWA_NO_ALT_ENTER));

    mWidth = 0;
    mHeight = 0;

    DXGI_SWAP_CHAIN_DESC1 actual_desc = {};
    mSwapChain->GetDesc1(&actual_desc);
    Resize(actual_desc.Width, actual_desc.Height);
}
