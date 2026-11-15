#pragma once

enum class EShaderType
{
	Vertex,
	Pixel,
	Mesh,
	Amplification,
	Compute,

	NumShaderTypes
};

class ShaderCompiler
{
public:
	ShaderCompiler(uint8_t inShaderModelMajor, uint8_t inShaderModelMinor);

	ComPtr<ID3DBlob> CompileFromFile(const char* inShaderPath, const char* inEntryPoint, EShaderType inType);

private:
	uint8_t mShaderModelMajor;
	uint8_t mShaderModelMinor;
};