-- Common paths.
-- These are relative to the currently executing script file (which is in Build folder).
ROOT            = "../"
NECTARINE_DIR   = ROOT .. "Nectarine/"  -- Directory of Nectarine's source code.
THIRD_PARTY_DIR = ROOT .. "ThirdParty/" -- Directory of third party libraries.
TARGET_DIR      = _ACTION .. "/"        -- Specifies where the generated solution and project files will be placed including output binaries.
                                        -- The name of the folder is based on the current action we are performing,
                                        --  e.g. vs2022 means we creating Visual Studio 2022 files and thus will place in vs2022 folder.

-- Common names
SOLUTION_NAME     = "Nectarine"
NCR_LIBRARY_NAME  = SOLUTION_NAME
NCR_RENDERER_NAME = "Nectarine Renderer"
NCR_RAY_TRACER_NAME = "Ray Tracer"

function compileThirdPartyLibrary(name)
    printf("Added %s", name)
    includedirs (THIRD_PARTY_DIR .. name)
    files {
        (THIRD_PARTY_DIR .. name .. "/*.cpp"),
        (THIRD_PARTY_DIR .. name .. "/*.h"),
        (THIRD_PARTY_DIR .. name .. "/*.hpp"),
        (THIRD_PARTY_DIR .. name .. "/*.inl"),
    }
end

function runtimeDependency(source, destination)
    postbuildcommands {
        ("{COPY} \"../ThirdParty/" .. source .. "\" \"$(OutDir)" .. destination .. "\"")
    }
end

function addFiles(projectName)
    files {
        (ROOT .. projectName .. "/**.cpp"),
        (ROOT .. projectName .. "/**.c"),
        (ROOT .. projectName .. "/**.inl"),

        (ROOT .. projectName .. "/**.h"),
        (ROOT .. projectName .. "/**.hpp"),

        (ROOT .. projectName .. "/**.hlsl"),
        (ROOT .. projectName .. "/**.hlsli"),
    }
end

-- Include a third party library in a project
function addThirdPartyLibrary(name)
    printf("Added %s", name)
    files {
        (THIRD_PARTY_DIR .. name .. "/**.cpp"),
        (THIRD_PARTY_DIR .. name .. "/**.c"),
        (THIRD_PARTY_DIR .. name .. "/**.h"),
        (THIRD_PARTY_DIR .. name .. "/**.hpp"),
        (THIRD_PARTY_DIR .. name .. "/**.inl"),
    }
end

solution (SOLUTION_NAME)
    -- Place the solution and project files in TARGET_DIR
    location (TARGET_DIR)
    configurations { "Debug", "Release" }
    platforms { "Win64" }
    language "C++"
	cppdialect "C++23"
    startproject(NCR_RENDERER_NAME)
    symbols "On"
    multiprocessorcompile "On"
    rtti "Off"
    warnings "Extra"
    disablewarnings { 
        "4201" -- nonstandard extension used : nameless struct/union
    }
    defines { "_CRT_SECURE_NO_WARNINGS" }
    -- Compiled binaries go into folders based on build configurations
    targetdir (TARGET_DIR .. "%{cfg.buildcfg}")
    -- Directory for intermediate files
    objdir (TARGET_DIR .. "%{prj.name}.dir/%{cfg.buildcfg}")
    systemversion "latest"

    filter { "platforms:Win64" }
        system "Windows"
        architecture "x86_64"

    filter "configurations:Debug"
        runtime  "Debug"
        optimize "Off"
        defines { "NCR_DEBUG" }

    filter "configurations:Release"
        runtime  "Release"
	    optimize "Full"
        defines { "NCR_RELEASE" }
    
	filter {}

    --=============================================
    -- Nectarine
    --   Static Library
    --=============================================

    project (NCR_LIBRARY_NAME)
        kind "StaticLib"
        pchheader ("Pch.h")
        pchsource (NECTARINE_DIR .. "Pch.cpp")

        addFiles("%{prj.name}")

        includedirs {
            ROOT,
            ROOT .. "Nectarine/",
        }

        filter ("files:" .. THIRD_PARTY_DIR .. "**")
            enablepch "Off"
            warnings "Off"
        filter {}

        addThirdPartyLibrary("D3D12")
        addThirdPartyLibrary("DirectXMath")
        addThirdPartyLibrary("DirectXTex")
        addThirdPartyLibrary("DXC")
        addThirdPartyLibrary("ImGui")
        addThirdPartyLibrary("SimpleMath")
        addThirdPartyLibrary("TinyOBJ")

        includedirs {
            (THIRD_PARTY_DIR .. "D3D12/Include/"),
            (THIRD_PARTY_DIR .. "DirectXMath/Include/"),
            (THIRD_PARTY_DIR .. "DirectXTex/Include/"),
            (THIRD_PARTY_DIR .. "DXC/Include/"),
            (THIRD_PARTY_DIR .. "ImGui/"),
            (THIRD_PARTY_DIR .. "SimpleMath/"),
            (THIRD_PARTY_DIR .. "TinyOBJ/"),
        }

        links {
            "d3d12",
            "dxgi",
            "dxguid",
            "DirectXTex.lib",
            "dxcompiler.lib"
        }

        filter "configurations:Debug"
		    libdirs {
                THIRD_PARTY_DIR .. "DirectXTex/Lib/Debug"
            }

	    filter "configurations:Release"
 		    libdirs {
                THIRD_PARTY_DIR .. "DirectXTex/Lib/Release"
            }

	    filter {}

    --=============================================
    -- Nectarine Renderer
    --   Executable
    --=============================================

    project (NCR_RENDERER_NAME)
        kind "WindowedApp"

        includedirs {
            ROOT,
            ROOT .. "%{prj.name}",
        }

        includedirs {
            (THIRD_PARTY_DIR .. "D3D12/Include/"),
            (THIRD_PARTY_DIR .. "DirectXMath/Include/"),
            (THIRD_PARTY_DIR .. "DirectXTex/Include/"),
            (THIRD_PARTY_DIR .. "DXC/Include/"),
            (THIRD_PARTY_DIR .. "ImGui/"),
            (THIRD_PARTY_DIR .. "SimpleMath/"),
            (THIRD_PARTY_DIR .. "TinyOBJ/"),
        }

        addFiles("%{prj.name}")

        links {
            "Nectarine"
        }

        -- Disable compilation for HLSL files
        filter "files:../Nectarine Renderer/**.hlsl"
            buildaction "None"
        filter {}

        -- runtimeDependency("DXC/Bin/dxcompiler.dll", "")
        postbuildcommands {
            ("{COPY} ../../ThirdParty/DXC/Bin/dxcompiler.dll %{cfg.buildcfg}/")
        }

        debugdir (ROOT .. NCR_RENDERER_NAME .. "/")

    --=============================================
    -- Ray Tracer
    --   Executable
    --=============================================

    project (NCR_RAY_TRACER_NAME)
        kind "WindowedApp"

        includedirs {
            ROOT,
            ROOT .. "%{prj.name}",
        }

        includedirs {
            (THIRD_PARTY_DIR .. "D3D12/Include/"),
            (THIRD_PARTY_DIR .. "DirectXMath/Include/"),
            (THIRD_PARTY_DIR .. "DirectXTex/Include/"),
            (THIRD_PARTY_DIR .. "DXC/Include/"),
            (THIRD_PARTY_DIR .. "ImGui/"),
            (THIRD_PARTY_DIR .. "SimpleMath/"),
        }

        addFiles("%{prj.name}")

        links {
            "Nectarine"
        }

        -- Disable compilation for HLSL files
        filter "files:../Ray Tracer/**.hlsl"
            buildaction "None"
        filter {}

        -- runtimeDependency("DXC/Bin/dxcompiler.dll", "")
        postbuildcommands {
            ("{COPY} ../../ThirdParty/DXC/Bin/dxcompiler.dll %{cfg.buildcfg}/")
        }

        debugdir (ROOT .. NCR_RAY_TRACER_NAME .. "/")
