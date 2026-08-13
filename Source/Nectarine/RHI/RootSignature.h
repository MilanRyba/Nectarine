#pragma once

#include "GraphicsObject.h"

class RootSignature : public GraphicsObject
{
public:
	RootSignature(Device* inDevice);

	void AddRootConstants(uint32_t inNum32BitValues, uint32_t inShaderRegister, uint32_t inRegisterSpace, 
		D3D12_SHADER_VISIBILITY inVisibility = D3D12_SHADER_VISIBILITY_ALL);

	void AddRootCBV(uint32_t inShaderRegister, uint32_t inRegisterSpace, D3D12_SHADER_VISIBILITY inVisibility = D3D12_SHADER_VISIBILITY_ALL);
	void AddRootSRV(uint32_t inShaderRegister, uint32_t inRegisterSpace, D3D12_SHADER_VISIBILITY inVisibility = D3D12_SHADER_VISIBILITY_ALL);
	void AddRootUAV(uint32_t inShaderRegister, uint32_t inRegisterSpace, D3D12_SHADER_VISIBILITY inVisibility = D3D12_SHADER_VISIBILITY_ALL);

	void AddStaticSampler(uint32_t inShaderRegister, uint32_t inRegisterSpace, 
		D3D12_FILTER inFilter, D3D12_TEXTURE_ADDRESS_MODE inWrapMode, D3D12_COMPARISON_FUNC inComparisonFunc = D3D12_COMPARISON_FUNC_NONE);

	/// Serialize and create root signature.
	/// The creation process uses visibilities of each root parameter to deny access to correct shader stages.
	/// Nectarine uses bindless resources and so the flag for directly indexing CBV/SRV/UAV heap is set.
	/// @param inName Name of the root signature.
	/// @param inFlags Additional flags to use.
	void Bake(const char* inName, D3D12_ROOT_SIGNATURE_FLAGS inFlags = D3D12_ROOT_SIGNATURE_FLAG_NONE);

	ID3D12RootSignature* GetRootSignature() const { return mRootSignature.Get(); }

	static constexpr uint32_t sMaxNumRootParameters = 8;

private:
	ComPtr<ID3D12RootSignature> mRootSignature;
	std::array<CD3DX12_ROOT_PARAMETER1, sMaxNumRootParameters> mRootParameters{};
	uint32_t mNumRootParameters;
	std::vector<D3D12_STATIC_SAMPLER_DESC> mStaticSamplers;
};
