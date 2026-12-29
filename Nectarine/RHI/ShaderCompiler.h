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

struct ShaderDefine
{
	ShaderDefine() = default;
	ShaderDefine(const char* inDefine, uint32_t inValue) : Value(std::format("{}={}", inDefine, inValue)) {}
	ShaderDefine(const char* inDefine) : Value(inDefine) {}

	std::string Value;
};

class ShaderCompiler
{
public:
	ShaderCompiler(uint8_t inShaderModelMajor, uint8_t inShaderModelMinor);

	ComPtr<ID3DBlob> CompileFromFile(const char* inShaderPath, const char* inEntryPoint, EShaderType inType, Span<ShaderDefine> inDefines = {});

private:
	uint8_t mShaderModelMajor;
	uint8_t mShaderModelMinor;
};