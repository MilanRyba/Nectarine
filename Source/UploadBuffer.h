#pragma once

inline uint32_t CalcConstantBufferByteSize(UINT byteSize)
{
	// Constant buffers must be a multiple of the minimum hardware allocation size (usually 256 bytes).
	return (byteSize + 255) & ~255;
}

template<typename T>
class UploadBuffer
{
public:
	UploadBuffer(ID3D12Device* inDevice, uint32_t inElementCount, bool inIsConstantBuffer)
		: mIsConstantBuffer(inIsConstantBuffer)
	{
		mElementByteSize = sizeof(T);

		if (mIsConstantBuffer)
			mElementByteSize = CalcConstantBufferByteSize(sizeof(T));

		D3D12_HEAP_PROPERTIES heap_props = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
		D3D12_RESOURCE_DESC resource_desc = CD3DX12_RESOURCE_DESC::Buffer(mElementByteSize * inElementCount);
		FatalErrorIfFailed(inDevice->CreateCommittedResource(&heap_props, D3D12_HEAP_FLAG_NONE, &resource_desc, 
			D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&mBuffer)));

		FatalErrorIfFailed(mBuffer->Map(0, nullptr, reinterpret_cast<void**>(&mMappedData)));
	}

	UploadBuffer(const UploadBuffer&) = delete;
	UploadBuffer& operator = (const UploadBuffer&) = delete;

	~UploadBuffer()
	{
		if (mBuffer)
			mBuffer->Unmap(0, nullptr);

		mMappedData = nullptr;
	}

	ID3D12Resource* Resource() const { return mBuffer.Get(); }

	void CopyData(uint32_t inElementIdx, const T& inData)
	{
		memcpy(mMappedData + inElementIdx * mElementByteSize, &inData, sizeof(T));
	}

private:
	ComPtr<ID3D12Resource> mBuffer;
	uint8_t* mMappedData = nullptr;

	uint32_t mElementByteSize = 0;
	bool mIsConstantBuffer = false;
};