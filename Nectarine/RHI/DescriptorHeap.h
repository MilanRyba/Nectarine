#pragma once

#include "GraphicsObject.h"

class Device;

struct Descriptor
{
	CD3DX12_CPU_DESCRIPTOR_HANDLE CPUHandle;
	CD3DX12_GPU_DESCRIPTOR_HANDLE GPUHandle;
	CD3DX12_CPU_DESCRIPTOR_HANDLE CPUOnlyHandle;
	uint32_t Index;

	Descriptor Offset(uint32_t inIndex, uint32_t inDescriptorSize) const
	{
		Descriptor d = *this;
		d.CPUHandle.Offset(inIndex, inDescriptorSize);
		d.GPUHandle.Offset(inIndex, inDescriptorSize);
		d.CPUOnlyHandle.Offset(inIndex, inDescriptorSize);
		d.Index += inIndex;
		return d;
	}
};

struct ResourceView
{
	ResourceView() : Index(cInvalidIndex) {}
	ResourceView(uint32_t inIndex) : Index(inIndex) {}
	ResourceView(const Descriptor& inDescriptor) : Index(inDescriptor.Index) {}

	void Invalidate() { Index = cInvalidIndex; }
	bool IsValid() const { return Index != cInvalidIndex; }

	operator uint32_t() const { return Index; }

	static const uint32_t cInvalidIndex = 0xffffffff;
	uint32_t Index;
};

inline const ResourceView cInvalidResourceView = ResourceView(0xffffffff);

/// Class representing a shader visible heap (of type CBV/SRV/UAV or Sampler).
class ShaderVisibleDescriptorHeap : public GraphicsObject
{
public:
	ShaderVisibleDescriptorHeap(Device* inDevice, uint32_t inNumDescriptors, D3D12_DESCRIPTOR_HEAP_TYPE inType);

	/// Allocate new descriptor.
	Descriptor Allocate();
	void Free(ResourceView& inView);
	void Free(D3D12_CPU_DESCRIPTOR_HANDLE inCPUHandle);

	ResourceView GetResourceView(D3D12_CPU_DESCRIPTOR_HANDLE inHandle) const;
	// TODO: This function exists due to ImGui::Image() which requires D3D12_GPU_DESCRIPTOR_HANDLE.ptr
	// In the (near) future we will render ImGui ourselves.
	Descriptor DescriptorFromResourceView(ResourceView inResourceView) const;

	ID3D12DescriptorHeap* GetHeap() const { return mHeap.Get(); }
	uint32_t GetDescriptorSize() const { return mDescriptorSize; }

private:
	
	ComPtr<ID3D12DescriptorHeap> mHeap;    ///< Shader visible heap that can be referenced by shaders.
	ComPtr<ID3D12DescriptorHeap> mCPUHeap; ///< Non shader visible heap.

	uint32_t mNumDescriptors;          ///< The number of descriptors that can be allocated from this heap.
	uint32_t mNumAllocatedDescriptors; ///< Number of allocated descriptors.
	std::vector<uint32_t> mDeadList;

	Descriptor mStartDescriptor; ///< References the first descriptor in the heap.
	D3D12_DESCRIPTOR_HEAP_TYPE mType;
	uint32_t mDescriptorSize;
};