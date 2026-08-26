#include "Pch.h"
#include "Texture.h"
#include "Device.h"

Texture::Texture(Device* inDevice, ID3D12ResourceX* inResource, const TextureSettings& inSettings)
	: GraphicsResource(inDevice, inResource), mSettings(inSettings)
{
}

Texture::~Texture()
{
	GetDevice()->FreeResourceDescriptor(mSRV);
	GetDevice()->FreeResourceDescriptor(mUAV);
}
