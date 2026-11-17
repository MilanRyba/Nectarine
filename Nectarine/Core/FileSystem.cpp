#include "Pch.h"
#include "FileSystem.h"

namespace Path {

    bool FileExists(const char* inFilePath)
    {
        DWORD attributes = GetFileAttributesA(inFilePath);
        return (attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY));
    }

    bool DirectoryExists(const char* inDirectoryPath)
    {
        DWORD attributes = GetFileAttributesA(inDirectoryPath);
        return (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY));
    }

    static bool IsSlash(const char inChar)
    {
        return inChar == '/' || inChar == '\\';
    }

    std::string_view GetFileName(std::string_view inFilePath)
    {
        // 'it' is a reverse iterator pointing to the last slash in inFilePath
        auto it = std::find_if(inFilePath.rbegin(), inFilePath.rend(), [](const char inChar)
            {
                return IsSlash(inChar);
            });

        if (it == inFilePath.rend())
            return inFilePath;

        // it.base() returns a const iterator pointing at the first character of the file name (it moves the reverse iterator back one spot)
        // By subtracting inFilePath.begin() we obtain the index of the first file name character
        // (substr() takes in an index and not an iterator - the minus operator returns the number of elements between two iterators)
        return inFilePath.substr(it.base() - inFilePath.begin());
    }

    std::string_view GetFileNameWithoutExtension(std::string_view inFilePath)
    {
        std::string_view file_name = GetFileName(inFilePath);

        // Find the first occurence of a dot
        size_t dot_pos = file_name.find('.');

        if (dot_pos == std::string_view::npos)
            return file_name;

        // Second parameter is the requested length, i.e. number of characters
        // ("Include everything that precedes the dot, excluding the dot")
        return file_name.substr(0, dot_pos);
    }

    std::string_view GetExtension(std::string_view inFilePath)
    {
        // Search for the first occurance of a dot from back
        size_t dot_pos = inFilePath.rfind('.');

        if (dot_pos == std::string_view::npos)
            return "";

        // Second parameter is the requested length, i.e. number of characters
        // ("Include everything that precedes the dot, excluding the dot")
        return inFilePath.substr(dot_pos + 1);
    }

    std::string_view Path::GetDirectory(std::string_view inFilePath)
    {
        std::string_view file_name = GetFileName(inFilePath);
        return inFilePath.substr(0, inFilePath.length() - file_name.length());
    }

}
