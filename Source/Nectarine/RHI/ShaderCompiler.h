#pragma once

enum class EShaderType
{
	Vertex,
	Pixel,
};

class ShaderCompiler
{
public:
	ShaderCompiler();

	void* CompileFromFile(const char* inShaderPath, const char* inEntryPoint, EShaderType inType);

private:

};