#pragma once

class Device;

struct DescriptorAllocation
{
	D3D12_CPU_DESCRIPTOR_HANDLE CPUHandle = {};
	D3D12_GPU_DESCRIPTOR_HANDLE GPUHandle = {};
	uint32_t Index = uint32_t(-1);
};

class DescriptorHeap : public RefTarget<DescriptorHeap>
{
public:
	DescriptorHeap(Device* inDevice, uint32_t inNumDescriptors, D3D12_DESCRIPTOR_HEAP_TYPE inType);

	DescriptorAllocation Allocate();
	void Free(uint32_t inIndex);
	void Free(D3D12_CPU_DESCRIPTOR_HANDLE inHandle);

	uint32_t IndexFromHandle(D3D12_CPU_DESCRIPTOR_HANDLE inHandle) const;
	// TODO: This function exists due to ImGui::Image() which requires D3D12_GPU_DESCRIPTOR_HANDLE.ptr
	// In the (near) future we will render ImGui ourselves.
	DescriptorAllocation DescriptorFromIndex(uint32_t inIndex) const;

	ID3D12DescriptorHeap* GetHeap() const { return mHeap.Get(); }
	uint32_t GetDescriptorSize() const { return mDescriptorSize; }

private:
	ComPtr<ID3D12DescriptorHeap> mHeap;
	uint32_t mNumDescriptors;
	uint32_t mNumAllocatedDescriptors;
	std::vector<uint32_t> mDeadList;
	D3D12_DESCRIPTOR_HEAP_TYPE mType;
	uint32_t mDescriptorSize;
};
