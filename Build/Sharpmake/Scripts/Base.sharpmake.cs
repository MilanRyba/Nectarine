using Sharpmake;
using System;
using System.IO;

namespace Nectarine
{
	public static class Paths
	{
		/// <summary>
		/// Path to the currently executing sharpmake script.
		/// </summary>
		public static readonly string Sharpmake = Path.GetDirectoryName(Util.GetCurrentSharpmakeFileInfo().FullName);

		/// <summary>
		/// Path to the repository root.
		/// </summary>
		public static readonly string Root = Sharpmake.Remove(Sharpmake.IndexOf("\\Build\\Sharpmake\\Scripts"));

		/// <summary>
		/// Build directory containing Sharpmake, Visual Studio files and any output files.
		/// </summary>
		public static readonly string Build = Path.Combine(Root, "Build");

		/// <summary>
		/// Directory containg third party libraries.
		/// </summary>
		public static readonly string ThirdParty = Path.Combine(Root, "ThirdParty");
	}

	public static class Globals
	{
		public static readonly ITarget Target = new Target(
					Platform.win64,
					DevEnv.vs2022,
					Optimization.Debug | Optimization.Release | Optimization.Retail,
					OutputType.Lib);
	}

	/// <summary>
	/// Base project class that every project inherits from. Contains everything that a projects in this solution
	/// should have in common, such as where to put project files and output binaries and configuration for specific optimization.
	/// </summary>
	public class BaseProject : Project
    {
		/// <summary>
		/// BaseProject constructor.
		/// </summary>
		/// <param name="inProjectName">The project's name as seen in Visual Studio</param>
        public BaseProject(string inProjectName)
        {
            Name = inProjectName;

			// Tell Sharpmake that it should not make the file name lowercase
			IsFileNameToLower = false;

			AddTargets(Globals.Target);
		}

        [Configure]
        public virtual void ConfigureAll(Configuration conf, Target target)
        {
			// Project file names will be something like 'Nectarine_vs2022_win64'
            conf.ProjectFileName = "[project.Name]_[target.DevEnv]_[target.Platform]";

			// Gives a unique path for the project because Visual Studio does not like shared intermediate directories
			conf.ProjectPath = Path.Combine(Paths.Build, "[target.DevEnv]", conf.ProjectName);

			conf.Options.Add(Options.Vc.General.CharacterSet.Unicode);
			conf.Options.Add(Options.Vc.General.WindowsTargetPlatformVersion.Latest);

            conf.Options.Add(Options.Vc.Compiler.CppLanguageStandard.CPP23Preview);
			conf.Options.Add(Options.Vc.Compiler.MultiProcessorCompilation.Enable);
			conf.Options.Add(Options.Vc.Compiler.RTTI.Disable);

			// 'nonstandard extension used : nameless struct/union'
			conf.Options.Add(new Options.Vc.Compiler.DisableSpecificWarnings("4201"));

			conf.Defines.Add([
				"_HAS_EXCEPTIONS=0", 
				"_CRT_SECURE_NO_WARNINGS"]);
		}

		[Configure(Optimization.Debug)]
		public virtual void ConfigureDebug(Configuration conf, Target target)
		{
			conf.Options.Add(Options.Vc.General.DebugInformation.ProgramDatabase);

			conf.Options.Add(Options.Vc.Compiler.Optimization.Disable);
			conf.Options.Add(Options.Vc.Compiler.RuntimeLibrary.MultiThreadedDebugDLL);
		}

		[Configure(Optimization.Release)]
		public virtual void ConfigureRelease(Configuration conf, Target target)
		{
			conf.Options.Add(Options.Vc.General.DebugInformation.ProgramDatabase);

			conf.Options.Add(Options.Vc.Compiler.Optimization.MaximizeSpeed);
			conf.Options.Add(Options.Vc.Compiler.RuntimeLibrary.MultiThreadedDLL);
			conf.Options.Add(Options.Vc.Compiler.FavorSizeOrSpeed.FastCode);
		}

		[Configure(Optimization.Retail)]
		public virtual void ConfigureRetail(Configuration conf, Target target)
		{
			conf.Options.Add(Options.Vc.General.DebugInformation.Disable);

			conf.Options.Add(Options.Vc.Compiler.Optimization.FullOptimization);
			conf.Options.Add(Options.Vc.Compiler.RuntimeLibrary.MultiThreadedDLL);
			conf.Options.Add(Options.Vc.Compiler.FunctionLevelLinking.Enable);
			conf.Options.Add(Options.Vc.Compiler.Intrinsic.Enable);

			// TODO: Visual studio is saying something about this when compiling Retail
			conf.Options.Add(Options.Vc.Linker.LinkTimeCodeGeneration.UseLinkTimeCodeGeneration);
		}
	}

	/// <summary>
	/// Base class for our Nectarine projects.
	/// </summary>
	public class NCRProject : BaseProject
	{
		public NCRProject(string inProjectName)
			: base(inProjectName)
		{
			// Look for source files in a folder, inside the root directory, named after the project
			SourceRootPath = Path.Combine(Paths.Root, Name);

			// Tell Sharpmake to include hlsl shaders into the project
			// (SourceFilesExtensions is only needed when Sharpmake is discovering files automatically from SourceRootPath)
			SourceFilesExtensions.Add(".hlsl", ".hlsli");
		}

		[Configure]
		public new void ConfigureAll(Configuration conf, Target target)
		{
			base.ConfigureAll(conf, target);

			conf.IncludePaths.Add(Paths.Root);
			conf.IncludePaths.Add(Path.Combine(Paths.Root, Name));

			// Exclude hlsl files from the build process
			conf.SourceFilesBuildExcludeRegex.Add(@".*\.hlsl$");
		}

		[Configure(Optimization.Debug)]
		public new void ConfigureDebug(Configuration conf, Target target)
		{
			base.ConfigureDebug(conf, target);
			conf.Defines.Add("NCR_DEBUG");
		}

		[Configure(Optimization.Release)]
		public new void ConfigureRelease(Configuration conf, Target target)
		{
			base.ConfigureRelease(conf, target);
			conf.Defines.Add("NCR_RELEASE");
		}

		[Configure(Optimization.Retail)]
		public new void ConfigureRetail(Configuration conf, Target target)
		{
			base.ConfigureRetail(conf, target);
			conf.Defines.Add("NCR_RELEASE", "NCR_RETAIL");
		}
	}

	/// <summary>
	/// Base class for our projects of third party libraries.
	/// </summary>
	public class ThirdPartyLibrary : BaseProject
	{
		public ThirdPartyLibrary(string inProjectName)
			: base(inProjectName)
		{
			SourceRootPath = Path.Combine(Paths.ThirdParty, Name);
		}

		[Configure]
		public new void ConfigureAll(Configuration conf, Target target)
		{
			base.ConfigureAll(conf, target);

			// Turn off all warnings from third party libraries
			conf.Options.Add(Options.Vc.General.WarningLevel.Level0);

			// Add include paths that will later be imported in dependent projects
			conf.IncludePaths.Add(Path.Combine(Paths.ThirdParty, Name));

			if (target.OutputType == OutputType.Lib)
			{
				// We want this to output a static library
				conf.Output = Configuration.OutputType.Lib;
			}
		}
	}

}
