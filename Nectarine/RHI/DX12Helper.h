#pragma once

#include "d3d12.h"
#include "d3dx12/d3dx12.h"
#include "DirectXTex.h"

#include "Buffer.h"
#include "Texture.h"

namespace DX12 {

	inline D3D12_RESOURCE_DESC GetResourceDesc(const BufferSettings& inSettings)
	{
		D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(inSettings.Size, D3D12_RESOURCE_FLAG_NONE);
		if (EnumHasAllFlags(inSettings.Flags, EBufferFlags::UnorderedAccess))
			desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		return desc;
	}

	inline D3D12_RESOURCE_DESC GetResourceDesc(const TextureSettings& inSettings)
	{
		D3D12_RESOURCE_DESC desc = {};
		switch (inSettings.Type)
		{
		case ETextureType::Texture1D:
			NCR_UNREACHABLE_POINT;
			break;
		case ETextureType::Texture2D:
			// TODO: What about multisampling
			desc = CD3DX12_RESOURCE_DESC::Tex2D(inSettings.Format, inSettings.Width, inSettings.Height, inSettings.ArraySize, 
				inSettings.NumMips, inSettings.SampleCount);
			break;
		case ETextureType::Texture3D:
			NCR_UNREACHABLE_POINT;
			break;
		default:
			break;
		}

		if (EnumHasAllFlags(inSettings.Flags, ETextureFlags::UnorderedAccess))
			desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

		if (EnumHasAllFlags(inSettings.Flags, ETextureFlags::RenderTarget))
			desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

		if (EnumHasAllFlags(inSettings.Flags, ETextureFlags::DepthStencil))
			desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

		return desc;
	}

	// TODO: This will work only for non block compressed formats
	inline uint32_t GetRowPitch(DXGI_FORMAT inFormat, uint32_t inWidth, uint32_t inMip = 0)
	{
		uint32_t bytes_per_pixel = (uint32_t)DirectX::BitsPerPixel(inFormat) / 8;
		uint32_t num_pixels = Math::Max(1u, inWidth >> inMip);
		return bytes_per_pixel * num_pixels;
	}

	inline uint32_t GetSlicePitch(DXGI_FORMAT inFormat, uint32_t inWidth, uint32_t inHeight, uint32_t inMip = 0)
	{
		uint32_t bytes_per_pixel = (uint32_t)DirectX::BitsPerPixel(inFormat) / 8;
		uint32_t width  = Math::Max(1u, inWidth >> inMip);
		uint32_t height  = Math::Max(1u, inHeight >> inMip);
		return bytes_per_pixel * width * height;
	}

	inline const char* CommandListTypeToString(D3D12_COMMAND_LIST_TYPE inType)
	{
		switch (inType)
		{
		case D3D12_COMMAND_LIST_TYPE_DIRECT:        return "DIRECT";
		case D3D12_COMMAND_LIST_TYPE_BUNDLE:        return "BUNDLE";
		case D3D12_COMMAND_LIST_TYPE_COMPUTE:       return "COMPUTE";
		case D3D12_COMMAND_LIST_TYPE_COPY:          return "COPY";
		case D3D12_COMMAND_LIST_TYPE_VIDEO_DECODE:  return "DECODE";
		case D3D12_COMMAND_LIST_TYPE_VIDEO_PROCESS: return "PROCESS";
		case D3D12_COMMAND_LIST_TYPE_VIDEO_ENCODE:  return "ENCODE";
		default: return "";
		}
	}

	inline const char* DescriptorHeapTypeToString(D3D12_DESCRIPTOR_HEAP_TYPE inType)
	{
		switch (inType)
		{
		case D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV: return "CBV_SRV_UAV";
		case D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER:     return "SAMPLER";
		case D3D12_DESCRIPTOR_HEAP_TYPE_RTV:         return "RTV";
		case D3D12_DESCRIPTOR_HEAP_TYPE_DSV:         return "DSV";
		default: return "";
		}
	}

}