#include "Pch.h"
#include "Buffer.h"
#include "Device.h"

Buffer::Buffer(Device* inDevice, ID3D12ResourceX* inResource, const BufferSettings& inSettings)
	: GraphicsResource(inDevice, inResource), mSettings(inSettings)
{
}

Buffer::~Buffer()
{
	GetDevice()->FreeResourceDescriptor(mSRV);
	GetDevice()->FreeResourceDescriptor(mUAV);
}
