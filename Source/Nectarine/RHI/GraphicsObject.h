#pragma once

#include "Nectarine/Core/Reference.h"

class Device;

class GraphicsObject : public RefTarget<GraphicsObject>
{
public:
	GraphicsObject(Device* inDevice) : mDevice(inDevice) {}
	virtual ~GraphicsObject() = default;

	Device* GetDevice() const { return mDevice; }

private:
	Device* mDevice;
};

class GraphicsResource : public GraphicsObject
{
public:
	GraphicsResource(Device* inDevice, ID3D12ResourceX* inResource);
	~GraphicsResource();

	ID3D12ResourceX* GetResource() const { return mResource; }
	D3D12_GPU_VIRTUAL_ADDRESS GetGPUAddress() const { return mResource->GetGPUVirtualAddress(); }

	void SetResourceState(D3D12_RESOURCE_STATES inState) { mState = inState; }
	D3D12_RESOURCE_STATES GetResourceState() const { return mState; }

protected:
	ID3D12ResourceX* mResource;
	D3D12_RESOURCE_STATES mState = D3D12_RESOURCE_STATE_COMMON;
};
