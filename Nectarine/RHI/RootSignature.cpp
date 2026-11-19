#include "Pch.h"
#include "RootSignature.h"
#include "Device.h"

RootSignature::RootSignature(Device* inDevice)
	: GraphicsObject(inDevice), mNumRootParameters(0)
{
}

void RootSignature::AddRootConstants(uint32_t inNum32BitValues, uint32_t inShaderRegister, uint32_t inRegisterSpace, D3D12_SHADER_VISIBILITY inVisibility)
{
	CD3DX12_ROOT_PARAMETER1& parameter = mRootParameters[mNumRootParameters++];
	parameter.InitAsConstants(inNum32BitValues, inShaderRegister, inRegisterSpace, inVisibility);
}

void RootSignature::AddRootCBV(uint32_t inShaderRegister, uint32_t inRegisterSpace, D3D12_SHADER_VISIBILITY inVisibility)
{
	CD3DX12_ROOT_PARAMETER1& parameter = mRootParameters[mNumRootParameters++];
	parameter.InitAsConstantBufferView(inShaderRegister, inRegisterSpace, D3D12_ROOT_DESCRIPTOR_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE, inVisibility);
}

void RootSignature::AddRootSRV(uint32_t inShaderRegister, uint32_t inRegisterSpace, D3D12_SHADER_VISIBILITY inVisibility)
{
	CD3DX12_ROOT_PARAMETER1& parameter = mRootParameters[mNumRootParameters++];
	parameter.InitAsShaderResourceView(inShaderRegister, inRegisterSpace, D3D12_ROOT_DESCRIPTOR_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE, inVisibility);
}

void RootSignature::AddRootUAV(uint32_t inShaderRegister, uint32_t inRegisterSpace, D3D12_SHADER_VISIBILITY inVisibility)
{
	CD3DX12_ROOT_PARAMETER1& parameter = mRootParameters[mNumRootParameters++];
	parameter.InitAsUnorderedAccessView(inShaderRegister, inRegisterSpace, D3D12_ROOT_DESCRIPTOR_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE, inVisibility);
}

void RootSignature::AddStaticSampler(uint32_t inShaderRegister, uint32_t inRegisterSpace, D3D12_FILTER inFilter, D3D12_TEXTURE_ADDRESS_MODE inWrapMode, D3D12_COMPARISON_FUNC inComparisonFunc)
{
	D3D12_STATIC_SAMPLER_DESC sampler = {};
	sampler.Filter = inFilter;
	sampler.AddressU = inWrapMode;
	sampler.AddressV = inWrapMode;
	sampler.AddressW = inWrapMode;
	sampler.ComparisonFunc = inComparisonFunc;
	sampler.BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_BLACK;
	sampler.MaxAnisotropy = 8;
	sampler.MinLOD = 0.0f;
	sampler.MaxLOD = FLT_MAX;
	sampler.MipLODBias = 0.0f;

	sampler.ShaderRegister = inShaderRegister;
	sampler.RegisterSpace = inRegisterSpace;
	sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	mStaticSamplers.push_back(sampler);
}

void RootSignature::Bake(const char* inName, D3D12_ROOT_SIGNATURE_FLAGS inFlags)
{
	// Create visibility flags which deny access to all shader stages
	D3D12_ROOT_SIGNATURE_FLAGS visibility_flags =
		D3D12_ROOT_SIGNATURE_FLAG_DENY_VERTEX_SHADER_ROOT_ACCESS |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_PIXEL_SHADER_ROOT_ACCESS |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_AMPLIFICATION_SHADER_ROOT_ACCESS |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_MESH_SHADER_ROOT_ACCESS;

	// Go through each parameter and based on their visibility, allow access to shader stages
	for (uint32_t i = 0; i < mNumRootParameters; i++)
	{
		const CD3DX12_ROOT_PARAMETER1& parameter = mRootParameters[i];

		switch (parameter.ShaderVisibility)
		{
		case D3D12_SHADER_VISIBILITY_ALL:           visibility_flags = D3D12_ROOT_SIGNATURE_FLAG_NONE; break;
		case D3D12_SHADER_VISIBILITY_VERTEX:        visibility_flags &= ~D3D12_ROOT_SIGNATURE_FLAG_DENY_VERTEX_SHADER_ROOT_ACCESS; break;
		case D3D12_SHADER_VISIBILITY_HULL:          visibility_flags &= ~D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS; break;
		case D3D12_SHADER_VISIBILITY_DOMAIN:        visibility_flags &= ~D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS; break;
		case D3D12_SHADER_VISIBILITY_GEOMETRY:      visibility_flags &= ~D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS; break;
		case D3D12_SHADER_VISIBILITY_PIXEL:         visibility_flags &= ~D3D12_ROOT_SIGNATURE_FLAG_DENY_PIXEL_SHADER_ROOT_ACCESS; break;
		case D3D12_SHADER_VISIBILITY_AMPLIFICATION: visibility_flags &= ~D3D12_ROOT_SIGNATURE_FLAG_DENY_AMPLIFICATION_SHADER_ROOT_ACCESS; break;
		case D3D12_SHADER_VISIBILITY_MESH:          visibility_flags &= ~D3D12_ROOT_SIGNATURE_FLAG_DENY_MESH_SHADER_ROOT_ACCESS; break;
		default: NCR_UNREACHABLE_POINT;
		}
	}

	inFlags |= visibility_flags;
	inFlags |= D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED;

	uint32_t sampler_shader_register = 0;
	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP);
	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP);
	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_BORDER);

	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_WRAP);
	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_CLAMP);
	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_BORDER);

	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_ANISOTROPIC, D3D12_TEXTURE_ADDRESS_MODE_WRAP);
	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_ANISOTROPIC, D3D12_TEXTURE_ADDRESS_MODE_CLAMP);
	AddStaticSampler(sampler_shader_register++, 0, D3D12_FILTER_ANISOTROPIC, D3D12_TEXTURE_ADDRESS_MODE_BORDER);

	CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC desc;
	desc.Init_1_1(mNumRootParameters, mRootParameters.data(), (uint32_t)mStaticSamplers.size(), mStaticSamplers.data(), inFlags);

	ComPtr<ID3DBlob> signature, error;
	D3D12SerializeVersionedRootSignature(&desc, &signature, &error);
	if (error)
	{
		NCR_ASSERT_MSG(false, "Root Signature serialization error: {}", (char*)error->GetBufferPointer());
	}

	NCR_VERIFY_HR(GetDevice()->GetDevice()->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&mRootSignature)));
	NCR_VERIFY_HR(mRootSignature->SetName(TO_WSTRING(inName)));
}
