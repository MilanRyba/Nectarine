#include "Pch.h"
#include "DescriptorHeap.h"
#include "Device.h"
#include "DX12Helper.h"

DescriptorHeap::DescriptorHeap(Device* inDevice, uint32_t inNumDescriptors, D3D12_DESCRIPTOR_HEAP_TYPE inType)
	: mNumDescriptors(inNumDescriptors), mNumAllocatedDescriptors(0), mType(inType)
{
	ID3D12Device5* device = inDevice->GetDevice();
	bool shader_visible = mType == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV || mType == D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;

	D3D12_DESCRIPTOR_HEAP_DESC heap_desc = {};
	heap_desc.NumDescriptors = mNumDescriptors;
	heap_desc.Type = mType;
	heap_desc.Flags = shader_visible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	heap_desc.NodeMask = 0;

	NCR_DX12(device->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&mHeap)));

	std::string name = std::format("Descriptor Heap {}", DX12::DescriptorHeapTypeToString(mType));
	mHeap->SetName(TO_WSTRING(name.c_str()));


	mDeadList.reserve(mNumDescriptors);
	for (uint32_t i = 0; i < mNumDescriptors; i++)
		mDeadList.push_back(i);

	mDescriptorSize = device->GetDescriptorHandleIncrementSize(mType);
}

DescriptorAllocation DescriptorHeap::Allocate()
{
	// Lock

	NCR_ASSERT(mNumAllocatedDescriptors < mNumDescriptors, "Cannot allocate more descriptors");
	uint32_t idx = mDeadList[mNumAllocatedDescriptors];
	mNumAllocatedDescriptors++;

	// Unlock

	DescriptorAllocation alloc;
	alloc.Index = idx;
	alloc.CPUHandle = mHeap->GetCPUDescriptorHandleForHeapStart();
	alloc.CPUHandle.ptr += mDescriptorSize * alloc.Index;

	// TODO: Redo. Obviously we cannot call GetGPU...() on a non-shader visible heap.
	if (mType == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV)
	{
		alloc.GPUHandle = mHeap->GetGPUDescriptorHandleForHeapStart();
		alloc.GPUHandle.ptr += mDescriptorSize * alloc.Index;
	}
	return alloc;
}

void DescriptorHeap::Free(uint32_t inIndex)
{
	if (inIndex == uint32_t(-1))
		return;

	NCR_ASSERT(inIndex < mNumDescriptors);

	// Lock

	NCR_ASSERT(mNumAllocatedDescriptors > 0);
	mDeadList[mNumAllocatedDescriptors - 1] = inIndex;
	mNumAllocatedDescriptors--;

	// Unlock
}

void DescriptorHeap::Free(D3D12_CPU_DESCRIPTOR_HANDLE inHandle)
{
	if (inHandle.ptr != 0)
	{
		uint32_t index = IndexFromHandle(inHandle);
		Free(index);
	}
}

uint32_t DescriptorHeap::IndexFromHandle(D3D12_CPU_DESCRIPTOR_HANDLE inHandle) const
{
	// TODO: Cache start handle?
	NCR_ASSERT(inHandle.ptr >= mHeap->GetCPUDescriptorHandleForHeapStart().ptr);
	NCR_ASSERT(inHandle.ptr < mHeap->GetCPUDescriptorHandleForHeapStart().ptr + mDescriptorSize * mNumDescriptors);
	NCR_ASSERT((inHandle.ptr - mHeap->GetCPUDescriptorHandleForHeapStart().ptr) % mDescriptorSize == 0);
	return uint32_t((inHandle.ptr - mHeap->GetCPUDescriptorHandleForHeapStart().ptr) / mDescriptorSize);

}

DescriptorAllocation DescriptorHeap::DescriptorFromIndex(uint32_t inIndex) const
{
	DescriptorAllocation alloc;
	alloc.Index = inIndex;
	alloc.CPUHandle = CD3DX12_CPU_DESCRIPTOR_HANDLE(mHeap->GetCPUDescriptorHandleForHeapStart(), inIndex, mDescriptorSize);
	alloc.GPUHandle = CD3DX12_GPU_DESCRIPTOR_HANDLE(mHeap->GetGPUDescriptorHandleForHeapStart(), inIndex, mDescriptorSize);
	return alloc;
}
