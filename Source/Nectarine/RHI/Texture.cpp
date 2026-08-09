#include "Pch.h"
#include "Texture.h"

Texture::Texture(Device* inDevice, ID3D12ResourceX* inResource, const TextureSettings& inSettings)
	: GraphicsResource(inDevice, inResource), mSettings(inSettings)
{
}
