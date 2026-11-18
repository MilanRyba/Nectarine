#pragma once
#include <filesystem>
#include <string>

namespace Path {

	bool FileExists(const char* inFilePath);
	bool DirectoryExists(const char* inDirectoryPath);

	/// Return file name with extension.
	/// "Directory/File.txt" -> "File.txt".
	std::string_view GetFileName(std::string_view inFilePath);

	/// Return file name without extension.
	/// "Directory/File.txt" -> "File".
	std::string_view GetFileNameWithoutExtension(std::string_view inFilePath);

	/// Return file's extension.
	/// "Directory/File.txt" -> "txt".
	std::string_view GetExtension(std::string_view inFilePath);

	/// Return file's directory.
	/// "Directory/File.txt" -> "Directory/".
	std::string_view GetDirectory(std::string_view inFilePath);

	template<typename... Args>
	std::string Combine(Args&&... inArgs)
	{
		std::filesystem::path result;
		((result /= inArgs), ...);
		return result.string();
	}

}
