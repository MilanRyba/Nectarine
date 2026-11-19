#include "Pch.h"
#include "DescriptorHeap.h"
#include "Device.h"
#include "DX12Helper.h"

ShaderVisibleDescriptorHeap::ShaderVisibleDescriptorHeap(Device* inDevice, uint32_t inNumDescriptors, D3D12_DESCRIPTOR_HEAP_TYPE inType)
	: GraphicsObject(inDevice), mNumDescriptors(inNumDescriptors), mNumAllocatedDescriptors(0), mType(inType)
{
	NCR_ASSERT_MSG(mType == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV || mType == D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 
		"Shader visible descriptor heap must be either of CBV/SRV/UAV or Sampler type");

	ID3D12DeviceX* device = inDevice->GetDevice();

	D3D12_DESCRIPTOR_HEAP_DESC heap_desc = {};
	heap_desc.NumDescriptors = mNumDescriptors;
	heap_desc.Type = mType;
	heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
	heap_desc.NodeMask = 0;

	NCR_VERIFY_HR(device->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&mHeap)));
	std::string name = std::format("Shader Visible {} Descriptor Heap", DX12::DescriptorHeapTypeToString(mType));
	mHeap->SetName(TO_WSTRING(name.c_str()));

	// Create the non shader visible heap that is capable of storing the same number of descriptors as mHeap.
	// Usually a CPU heap would be used for staging descriptors and later copying them into mHeap for rendering.
	// However, we are exclusively using bindless resources, so the only reason why we need a non shader visible heap
	// is for commands such as ID3D12GraphicsCommandList::ClearUnorderedAccessViewFloat which require a D3D12_CPU_DESCRIPTOR_HANDLE
	// from a non shader visible heap.

	heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	NCR_VERIFY_HR(device->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&mCPUHeap)));
	name = std::format("Non Shader Visible {} Descriptor Heap", DX12::DescriptorHeapTypeToString(mType));
	mCPUHeap->SetName(TO_WSTRING(name.c_str()));

	mDeadList.reserve(mNumDescriptors);
	for (uint32_t i = 0; i < mNumDescriptors; i++)
		mDeadList.push_back(i);

	mStartDescriptor.CPUHandle = mHeap->GetCPUDescriptorHandleForHeapStart();
	mStartDescriptor.GPUHandle = mHeap->GetGPUDescriptorHandleForHeapStart();
	mStartDescriptor.CPUOnlyHandle = mCPUHeap->GetCPUDescriptorHandleForHeapStart();
	mStartDescriptor.Index = 0;

	mDescriptorSize = device->GetDescriptorHandleIncrementSize(mType);
}

Descriptor ShaderVisibleDescriptorHeap::Allocate()
{
	// Lock

	NCR_ASSERT_MSG(mNumAllocatedDescriptors < mNumDescriptors, "Cannot allocate more descriptors");
	uint32_t idx = mDeadList[mNumAllocatedDescriptors];
	mNumAllocatedDescriptors++;

	// Unlock

	Descriptor descriptor = mStartDescriptor.Offset(idx, mDescriptorSize);
	return descriptor;
}

void ShaderVisibleDescriptorHeap::Free(ResourceView& inView)
{
	NCR_ASSERT(inView.IsValid());

	// Lock

	NCR_ASSERT(mNumAllocatedDescriptors > 0);
	mDeadList[mNumAllocatedDescriptors - 1] = inView;
	mNumAllocatedDescriptors--;

	inView.Invalidate();

	// Unlock
}

void ShaderVisibleDescriptorHeap::Free(D3D12_CPU_DESCRIPTOR_HANDLE inCPUHandle)
{
	if (inCPUHandle.ptr != 0)
	{
		ResourceView index = GetResourceView(inCPUHandle);
		Free(index);
	}
}

ResourceView ShaderVisibleDescriptorHeap::GetResourceView(D3D12_CPU_DESCRIPTOR_HANDLE inHandle) const
{
	NCR_ASSERT(inHandle.ptr >= mStartDescriptor.CPUHandle.ptr);
	NCR_ASSERT(inHandle.ptr < mStartDescriptor.CPUHandle.ptr + mDescriptorSize * mNumDescriptors);
	NCR_ASSERT((inHandle.ptr - mStartDescriptor.CPUHandle.ptr) % mDescriptorSize == 0);
	return ResourceView(uint32_t(inHandle.ptr - mStartDescriptor.CPUHandle.ptr) / mDescriptorSize);
}

Descriptor ShaderVisibleDescriptorHeap::DescriptorFromResourceView(ResourceView inResourceView) const
{
	return mStartDescriptor.Offset(inResourceView.Index, mDescriptorSize);
}
