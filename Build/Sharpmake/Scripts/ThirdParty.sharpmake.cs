using Sharpmake;
using System;
using System.IO;

namespace Nectarine
{
	public static class DXC
	{
		public static void AddDependency(Project.Configuration conf)
		{
			conf.IncludePaths.Add(Path.Combine(Paths.ThirdParty, "DXC", "Include"));
			conf.LibraryPaths.Add(Path.Combine(Paths.ThirdParty, "DXC", "Lib"));
			conf.LibraryFiles.Add("dxcompiler.lib");
		}

		public static void Deploy(Project.Configuration conf)
		{
			string dxcDll = Path.Combine(Paths.ThirdParty,	"DXC", "Bin", "dxcompiler.dll");
			conf.EventPostBuild.Add($@"copy /Y ""{dxcDll}"" ""$(TargetDir)""");
		}
	}

	public static class DirectXTex
	{
		public static void AddDependency(Project.Configuration conf, Target target)
		{
			conf.IncludePaths.Add(Path.Combine(Paths.ThirdParty, "DirectXTex", "Include"));

			if (target.Optimization == Optimization.Debug)
				conf.LibraryPaths.Add(Path.Combine(Paths.ThirdParty, "DirectXTex", "Lib", "Debug"));
			else
				conf.LibraryPaths.Add(Path.Combine(Paths.ThirdParty, "DirectXTex", "Lib", "Release"));

			conf.LibraryFiles.Add("DirectXTex.lib");
		}
	}

	public static class DirectXMath
	{
		public static void AddDependency(Project.Configuration conf)
		{
			conf.IncludePaths.Add(Path.Combine(Paths.ThirdParty, "DirectXMath", "Include"));
		}
	}

	public static class DirectX12
	{
		public static void AddDependency(Project.Configuration conf)
		{
			conf.IncludePaths.Add(Path.Combine(Paths.ThirdParty, "D3D12", "Include"));

			conf.LibraryFiles.Add("d3d12");
			conf.LibraryFiles.Add("dxgi");
			conf.LibraryFiles.Add("dxguid");
		}
	}

}
