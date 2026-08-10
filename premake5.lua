ROOT            = "." -- premake.exe is not located in the root
SOLUTION_NAME   = "Nectarine"
PROJECT_NAME    = "Nectarine"
SOURCE_DIR      = "Source/"
THIRD_PARTY_DIR = "ThirdParty/"
TARGET_DIR      = "Build/"

function compileThirdPartyLibrary(name)
    printf("Added %s", name)
    includedirs ("$(SolutionDir)" .. THIRD_PARTY_DIR .. name)
    files {
        (THIRD_PARTY_DIR .. name .. "/*.cpp"),
        (THIRD_PARTY_DIR .. name .. "/*.h"),
        (THIRD_PARTY_DIR .. name .. "/*.hpp"),
        (THIRD_PARTY_DIR .. name .. "/*.inl"),
    }
end

function runtimeDependency(source, destination)
    postbuildcommands {
        ("{COPY} \"$(SolutionDir)ThirdParty/" .. source .. "\" \"$(OutDir)" .. destination .. "/\"")
    }
end

solution (SOLUTION_NAME)
    basedir (ROOT)
    configurations { "Debug", "Release" }
    platforms { "Win64" }
    language "C++"
	cppdialect "C++23"
    startproject(PROJECT_NAME)
    symbols "On"
    multiprocessorcompile "On"
    rtti "Off"
    warnings "Extra"
    defines { "_CRT_SECURE_NO_WARNINGS" }
    targetdir (TARGET_DIR .. "$(ProjectName)_$(Configuration)")
    objdir (TARGET_DIR .. "$(ProjectName).dir")

    filter { "platforms:Win64" }
        system "Windows"
        architecture "x86_64"

    filter "configurations:Debug"
        runtime  "Debug"
        optimize "Off"
		defines  { "_DEBUG" }

    filter "configurations:Release"
        runtime  "Release"
	    optimize "Full"
		defines  { "_RELEASE" }
    
	filter {}

    project (PROJECT_NAME)
        location (ROOT)
        pchheader ("Pch.h")
        pchsource (SOURCE_DIR .. "Pch.cpp")
        systemversion "latest"
        kind "WindowedApp"

        includedirs {
            SOURCE_DIR
        }

        files {
            (SOURCE_DIR .. "**.h"),
			(SOURCE_DIR .. "**.hpp"),
			(SOURCE_DIR .. "**.cpp"),
			(SOURCE_DIR .. "**.inl"),
			(SOURCE_DIR .. "**.c"),
        }

        filter "configurations:Debug"
            defines { "NCR_DEBUG" }
        filter "configurations:Release"
            defines { "NCR_RELEASE" }
        filter {}

        filter ("files:" .. THIRD_PARTY_DIR .. "**")
            enablepch "Off"
            warnings "Off"
        filter {}

        includedirs {
            "$(SolutionDir)" .. THIRD_PARTY_DIR .. "D3D12/include",
            "$(SolutionDir)" .. THIRD_PARTY_DIR .. "DirectXMath/include",
            "$(SolutionDir)" .. THIRD_PARTY_DIR .. "DirectXTex/Include",
            "$(SolutionDir)" .. THIRD_PARTY_DIR .. "DXC/include",
        }

        runtimeDependency("DXC/bin/dxcompiler.dll", "")

        compileThirdPartyLibrary("SimpleMath")
        compileThirdPartyLibrary("ImGui")

        links {
            "d3d12",
            "dxgi",
            "dxguid",
            "DirectXTex.lib",
            "dxcompiler.lib"
        }

        filter "configurations:Debug"
		    libdirs {
                "$(SolutionDir)" .. THIRD_PARTY_DIR .. "DirectXTex/Lib/Debug"
            }

	    filter "configurations:Release"
 		    libdirs {
                 "$(SolutionDir)" .. THIRD_PARTY_DIR .. "DirectXTex/Lib/Release"
            }

	    filter {}
