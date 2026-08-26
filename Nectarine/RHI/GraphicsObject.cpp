#include "Pch.h"
#include "GraphicsObject.h"
#include "Device.h"

ID3D12DeviceX* GraphicsObject::GetD3D12Device() const
{
	return mDevice->GetDevice();
}

GraphicsResource::GraphicsResource(Device* inDevice, ID3D12ResourceX* inResource)
	: GraphicsObject(inDevice), mResource(inResource)
{
}

GraphicsResource::~GraphicsResource()
{
	if (mResource)
		GetDevice()->DeferRelease(mResource);

	mResource = nullptr;
}

void GraphicsResource::ReleaseImmediately()
{
	if (mResource)
		mResource->Release();

	mResource = nullptr;
}
