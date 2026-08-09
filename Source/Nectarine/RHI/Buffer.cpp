#include "Pch.h"
#include "Buffer.h"

Buffer::Buffer(Device* inDevice, ID3D12ResourceX* inResource, const BufferSettings& inSettings)
	: GraphicsResource(inDevice, inResource), mSettings(inSettings)
{
}
