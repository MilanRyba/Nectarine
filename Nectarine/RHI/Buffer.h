#pragma once

#include "GraphicsObject.h"
#include "DescriptorHeap.h"

enum class EBufferFlags : uint8_t
{
	None = 0,
	ShaderResource = 1 << 0,
	UnorderedAccess = 1 << 1,

	// The resource will be create on upload heap
	Upload = 1 << 2,

	Readback = 1 << 3,
};
DECLARE_ENUM_CLASS_OPERATORS(EBufferFlags)

struct BufferSettings
{
	uint64_t Size = 0;        // Size in bytes of the buffer resource
	uint32_t ElementSize = 1; // Size in bytes of the underlying buffer elements
	DXGI_FORMAT Format = DXGI_FORMAT_UNKNOWN;
	EBufferFlags Flags = EBufferFlags::None;       // Flags which determine the buffer usage

	static BufferSettings CreateVertexBuffer(uint64_t inNumVertices, uint32_t inVertexSize, EBufferFlags inFlags = EBufferFlags::None)
	{
		return { .Size = inNumVertices * inVertexSize, .ElementSize = inVertexSize, .Flags = inFlags };
	}

	static BufferSettings CreateStructured(uint32_t inNumElements, uint32_t inElementSize, EBufferFlags inFlags = EBufferFlags::None)
	{
		return { .Size = inNumElements * inElementSize, .ElementSize = inElementSize, .Flags = inFlags | EBufferFlags::ShaderResource };
	}

	static BufferSettings CreateReadback(uint32_t inNumBytes)
	{
		NCR_ASSERT(inNumBytes % 4 == 0);
		return { .Size = inNumBytes, .ElementSize = 4, .Flags = EBufferFlags::Readback};
	}
};

class Buffer : public GraphicsResource
{
public:
	Buffer(Device* inDevice, ID3D12ResourceX* inResource, const BufferSettings& inSettings);
	~Buffer();

	const BufferSettings& GetSettings() const { return mSettings; }
	uint8_t* GetMappedData() const { return mMappedData; }
	uint64_t GetSize() const { return mSettings.Size; }
	uint32_t GetElementSize() const { return mSettings.ElementSize; }

	D3D12_VERTEX_BUFFER_VIEW GetVertexBufferView() const
	{
		D3D12_VERTEX_BUFFER_VIEW view;
		view.BufferLocation = mResource->GetGPUVirtualAddress();
		view.StrideInBytes = mSettings.ElementSize;
		view.SizeInBytes = static_cast<uint32_t>(mSettings.Size);
		return view;
	}

	D3D12_INDEX_BUFFER_VIEW GetIndexBufferView() const
	{
		D3D12_INDEX_BUFFER_VIEW view;
		view.BufferLocation = mResource->GetGPUVirtualAddress();
		view.Format = mSettings.Format;
		view.SizeInBytes = static_cast<uint32_t>(mSettings.Size);
		return view;
	}

	ResourceView GetSRV() const { return mSRV; }
	ResourceView GetUAV() const { return mUAV; }

	friend class Device;

private:
	const BufferSettings mSettings;

	uint8_t* mMappedData = nullptr;

	ResourceView mSRV;
	ResourceView mUAV;
};
