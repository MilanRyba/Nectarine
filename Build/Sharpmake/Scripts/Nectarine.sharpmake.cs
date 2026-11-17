using Sharpmake;
using System.IO;

// This module attribute controls how the debug project will be named.
[module: Sharpmake.DebugProjectName("Sharpmake.Nectarine")]

// Include other Sharpmake files
[module: Sharpmake.Include("*.sharpmake.cs")]

namespace Nectarine
{
	// In reality, third party projects only need to set their name trough the base constructor.
	// IMPORTANT: The project's name must match the folder name in which the source code is located.

	[Sharpmake.Generate]
	public class TinyObjLibrary : ThirdPartyLibrary
	{
		public TinyObjLibrary() : base("TinyObj") {}
	}

	[Sharpmake.Generate]
	public class CGltfLibrary : ThirdPartyLibrary
	{
		public CGltfLibrary() : base("cgltf") {}
	}

	[Sharpmake.Generate]
	public class ImGuiLibrary : ThirdPartyLibrary
	{
		public ImGuiLibrary() : base("ImGui") {}
	}

	[Sharpmake.Generate]
	public class SimpleMathLibrary : ThirdPartyLibrary
	{
		public SimpleMathLibrary() : base("SimpleMath") {}
	}

	[Sharpmake.Generate]
	public class MeshOptimizerLibrary : ThirdPartyLibrary
	{
		public MeshOptimizerLibrary() : base("meshoptimizer") { }
	}

	[Sharpmake.Generate]
    public class NectarineLibrary : NCRProject
    {
        public NectarineLibrary()
			: base("Nectarine") {}

		[Configure]
		public new void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);

			conf.PrecompHeader = "Pch.h";
			conf.PrecompSource = "Pch.cpp";

			// Nectarine library depends on these third party libraries. Using AddPublicDependency()
			// automatically adds all the necessary include paths.
			conf.AddPublicDependency<TinyObjLibrary>(target);
			conf.AddPublicDependency<CGltfLibrary>(target);
			conf.AddPublicDependency<ImGuiLibrary>(target);
			conf.AddPublicDependency<SimpleMathLibrary>(target);
			conf.AddPublicDependency<MeshOptimizerLibrary>(target);

			// These libraries don't have any source code so there is no point in creating a project.
			// Instead we create static classes that handle adding include paths and linking precompiled libraries.
			DXC.AddDependency(conf);
			DirectXTex.AddDependency(conf, target);
			DirectXMath.AddDependency(conf);
			DirectX12.AddDependency(conf);

			if (target.OutputType == OutputType.Lib)
			{
				conf.Output = Configuration.OutputType.Lib;
			}
		}
	}

	[Sharpmake.Generate]
	public class ClusteredForwardProject : NCRProject
	{
		public ClusteredForwardProject()
			: base("ClusteredForward") {}

		[Configure]
		public new void ConfigureAll(Configuration conf, Target target)
		{
            base.ConfigureAll(conf, target);

			// This line tells Sharpmake that this project has a dependency on the
			// library project. This will cause all exported include paths and
			// exported defines to be automatically added to this project.
			conf.AddPrivateDependency<NectarineLibrary>(target);

			// Add a post-build command that adds DXC's dll into the folder with the executable
			DXC.Deploy(conf);

			// Set the working directory.
			// TODO: This will need to change for Retail builds
			conf.VcxprojUserFile = new Configuration.VcxprojUserFileSettings();
			conf.VcxprojUserFile.LocalDebuggerWorkingDirectory = @"[project.SourceRootPath]";

			conf.Output = Configuration.OutputType.Exe;
		}
	}

	[Sharpmake.Generate]
    public class NectarineSolution : Sharpmake.Solution
    {
        public NectarineSolution()
        {
			Name = "Nectarine";
            IsFileNameToLower = false;

			AddTargets(Globals.Target);
		}

        [Configure()]
        public void ConfigureAll(Configuration conf, Target target)
        {
            conf.SolutionFileName = Name;
			conf.SolutionPath = Path.Combine(Paths.Build, "[target.DevEnv]");

			// Put third party projects into folder inside Visual Studio's Solution explorer
			conf.AddProject<TinyObjLibrary>(target, solutionFolder: "ThirdParty");
			conf.AddProject<CGltfLibrary>(target, solutionFolder: "ThirdParty");
			conf.AddProject<ImGuiLibrary>(target, solutionFolder: "ThirdParty");
			conf.AddProject<SimpleMathLibrary>(target, solutionFolder:"ThirdParty");
			conf.AddProject<MeshOptimizerLibrary>(target, solutionFolder:"ThirdParty");

			conf.AddProject<NectarineLibrary>(target);

            conf.AddProject<ClusteredForwardProject>(target);

            conf.SetStartupProject<ClusteredForwardProject>();
		}
    }

    public static class Main
    {
        [Sharpmake.Main]
        public static void SharpmakeMain(Sharpmake.Arguments arguments)
        {
            arguments.Generate<NectarineSolution>();
        }
    }
}
