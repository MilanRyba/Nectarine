#pragma once

#include "GraphicsObject.h"
#include "DescriptorHeap.h"
#include <d3d12.h>

enum class EBufferFlags : uint8_t
{
	None = 0,

	/// Creates a shader resource view for this buffer.
	ShaderResource = 1 << 0,

	/// Creates an unordered access view for this buffer.
	UnorderedAccess = 1 << 1,

	/// The resource will be create on upload heap and 
	/// a pointer to its contents will be mapped, see GetMappedData().
	Upload = 1 << 2,

	/// The resource will be create on readback heap and 
	/// a pointer to its contents will be mapped, see GetMappedData().
	Readback = 1 << 3,

	Raw = 1 << 4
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

	uint32_t NumElements() const
	{
		return (uint32_t)Size / ElementSize;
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

/// Structure describing how a shader resource view should be created for a buffer resource.
struct BufferSRVSettings
{
	BufferSRVSettings(DXGI_FORMAT inFormat = DXGI_FORMAT_UNKNOWN, bool inRaw = false, uint32_t inFirstElement = 0, uint32_t inNumElements = 0)
		: Format(inFormat), Raw(inRaw), FirstElement(inFirstElement), NumElements(inNumElements)
	{}

	/// Specifies the viewing format. When data in the buffer are not described by a format, 
	/// such as structured buffers, set this to DXGI_FORMAT_UNKNOWN.
	DXGI_FORMAT Format;
	bool Raw;              ///< The buffer is to be used as a byte address buffer.
	uint32_t FirstElement; ///< Index of the first element to be accessed by the view.
	uint32_t NumElements;  ///< Number of elements accessible by the view.
};

struct VertexBufferView
{
	VertexBufferView()
		: Address(~0ull), NumElements(0), Stride(0), Offset(0) {}

	VertexBufferView(D3D12_GPU_VIRTUAL_ADDRESS inAddress, uint32_t inNumElements, uint32_t inStride, uint32_t inOffset)
		: Address(inAddress), NumElements(inNumElements), Stride(inStride), Offset(inOffset) {}

	D3D12_GPU_VIRTUAL_ADDRESS Address;
	uint32_t NumElements;
	uint32_t Stride; ///< Size in bytes of the vertex attribute
	uint32_t Offset; ///< Offset from buffer start
};

struct IndexBufferView
{
	IndexBufferView()
		: Address(~0ull), NumElements(0), Format(DXGI_FORMAT_UNKNOWN), Offset(0) {}

	IndexBufferView(D3D12_GPU_VIRTUAL_ADDRESS inAddress, uint32_t inNumElements, DXGI_FORMAT inFormat, uint32_t inOffset)
		: Address(inAddress), NumElements(inNumElements), Format(inFormat), Offset(inOffset) {}

	D3D12_GPU_VIRTUAL_ADDRESS Address;
	uint32_t NumElements;
	DXGI_FORMAT Format;
	uint32_t Offset; ///< Offset from buffer start
};
