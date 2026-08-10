#pragma once

#include "GraphicsObject.h"
#include "DirectXColors.h"

enum class ETextureFlags : uint8_t
{
	None = 0,
	ShaderResource  = 1 << 0,
	UnorderedAccess = 1 << 1,
	RenderTarget    = 1 << 2,
	DepthStencil    = 1 << 3,
};
DECLARE_ENUM_CLASS_OPERATORS(ETextureFlags)

enum class ETextureType : uint8_t
{
	Texture1D,
	Texture2D,
	Texture3D,
	TextureCube,
};

struct TextureClearValue
{
	enum class EClearValueType
	{
		None, Color, DepthStencil
	};

	struct DepthStencilData
	{
		DepthStencilData(float inDepth = 1.0f, uint8_t inStencil = 0)
			: Depth(inDepth), Stencil(inStencil) {}

		float Depth;
		uint8_t Stencil;
	};

	TextureClearValue()
		: Type(EClearValueType::None), DepthStencil(DepthStencilData()) {}

	TextureClearValue(const Color& inColor)
		: Type(EClearValueType::Color), Color(inColor) {}

	TextureClearValue(float inDepth, uint8_t inStencil)
		: Type(EClearValueType::Color)
	{
		DepthStencil.Depth = inDepth;
		DepthStencil.Stencil = inStencil;
	}

	EClearValueType Type;
	union
	{
		DepthStencilData DepthStencil;
		Color Color;
	};
};

struct TextureSettings
{
	uint32_t            Width         : 16   = 1;
	uint32_t            Height        : 16   = 1;
	uint32_t            Depth         : 12   = 1;
	uint32_t            ArraySize     : 12   = 1;
	uint32_t            NumMips       : 5    = 1;
	uint32_t            SampleCount   : 3    = 1;
	DXGI_FORMAT         Format               = DXGI_FORMAT_UNKNOWN;
	ETextureType        Type                 = ETextureType::Texture2D;
	ETextureFlags       Flags                = ETextureFlags::None;
	TextureClearValue   ClearValue           = TextureClearValue(Color(0, 0, 0, 1));

	static TextureSettings Create2D(uint32_t inWidth, uint32_t inHeight, DXGI_FORMAT inFormat, uint32_t inNumMips = 1,
		ETextureFlags inFlags = ETextureFlags::None, const TextureClearValue& inClearValue = TextureClearValue(Color(0, 0, 0, 1)), 
		uint32_t inSampleCount = 1)
	{
		NCR_ASSERT(inWidth > 0);
		NCR_ASSERT(inHeight > 0);

		TextureSettings settings = {};
		settings.Width = inWidth;
		settings.Height = inHeight;
		settings.Depth = 1;
		settings.NumMips = inNumMips;
		settings.SampleCount = inSampleCount;
		settings.Format = inFormat;
		settings.Flags = inFlags;
		settings.ClearValue = inClearValue;
		settings.Type = ETextureType::Texture2D;
		return settings;
	}
};

class Texture : public GraphicsResource
{
public:
	Texture(Device* inDevice, ID3D12ResourceX* inResource, const TextureSettings& inSettings);

	uint32_t GetWidth() const { return mSettings.Width; }
	uint32_t GetHeight() const { return mSettings.Height; }

	uint32_t GetSRV() const { return mSRV; }

	friend class Device;

private:
	const TextureSettings mSettings;

	uint32_t mSRV;
};