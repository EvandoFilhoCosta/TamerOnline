// Copyright TamerOnline. All Rights Reserved.

using System.Collections.Generic;
using System.Linq;
using Gauntlet;
using UnrealBuildTool;

namespace TamerOnline.Automation
{
	/// <summary>
	/// Shared options of the acceptance battery (docs/pipeline/acceptance-battery.md). Each is a UAT argument,
	/// e.g. -PktLag=75. The clients connect to the dedicated server on this machine.
	/// </summary>
	public class AcceptanceConfig : UnrealGame.UnrealTestConfig
	{
		/// <summary>Port of the dedicated server.</summary>
		[AutoParam(7777)]
		public int ServerPort;

		/// <summary>Folder for the result files (-PTTestOut); empty = Saved/Automation/PTTest.</summary>
		[AutoParam("")]
		public string PTTestOut;

		/// <summary>One-way lag added on each client, out and in (ms): 75 + 75 is about 150 ms round trip.</summary>
		[AutoParam(75)]
		public int PktLag;

		/// <summary>Packet loss on each client, out and in (%).</summary>
		[AutoParam(1)]
		public int PktLoss;

		/// <summary>The staff role the server gives every player (dev setting; the scenario demotes one bot itself).</summary>
		[AutoParam("GOD")]
		public string DevStaffRole;

		/// <summary>Diagnostic runs only: how many bots (1..3).</summary>
		[AutoParam(3)]
		public int PTBots;

		/// <summary>Diagnostic runs only: the steps to run, by key ("PickBody+Walk+Buff"); empty = all.</summary>
		[AutoParam("")]
		public string PTSteps;

		public override void ApplyToConfig(UnrealAppConfig AppConfig, UnrealSessionRole ConfigRole, IEnumerable<UnrealSessionRole> OtherRoles)
		{
			base.ApplyToConfig(AppConfig, ConfigRole, OtherRoles);

			// The base only gives the map to the server; a client's "map" is the server's address.
			if (ConfigRole.RoleType.IsClient())
			{
				AppConfig.CommandLineParams.GameMap = string.Format("127.0.0.1:{0}", ServerPort);
			}
		}

		public string OutArg()
		{
			return string.IsNullOrEmpty(PTTestOut) ? string.Empty : string.Format(" -PTTestOut=\"{0}\"", PTTestOut);
		}

		/// <summary>The run's shape, the same on the server and every bot.</summary>
		public string RunArgs()
		{
			string Args = string.Format(" -PTBots={0}", PTBots);
			return string.IsNullOrEmpty(PTSteps) ? Args : Args + string.Format(" -PTSteps={0}", PTSteps);
		}

		public string LagArgs()
		{
			return string.Format(" -PktLag={0} -PktIncomingLagMin={0} -PktIncomingLagMax={0} -PktLoss={1} -PktIncomingLoss={1}", PktLag, PktLoss);
		}
	}

	/// <summary>
	/// The M1 acceptance scenario (docs/m1-checkpoint.md §1): a dedicated server and 3 headless bots under lag and loss,
	/// driven by the PTTest module's Gauntlet controllers. Uncooked: the roles run UnrealEditor.exe -server / -game.
	/// RunUAT RunUnreal -project=... -build=Editor -test=TamerOnline.Automation.M1Acceptance
	/// </summary>
	public class M1Acceptance : UnrealTestNode<AcceptanceConfig>
	{
		public M1Acceptance(UnrealTestContext InContext) : base(InContext)
		{
		}

		public override AcceptanceConfig GetConfiguration()
		{
			AcceptanceConfig Config = base.GetConfiguration();
			Config.Map = "/Game/TamerOnline/Maps/L_Dev";
			Config.MaxDuration = 1200;
			// Each bot exits on its own after the last step; the run ends when every role is gone.
			Config.AllRolesExit = true;

			UnrealTestRole Server = Config.RequireRole(UnrealTargetRole.EditorServer);
			Server.Controllers.Add("PTM1ServerController");
			Server.CommandLine += string.Format(" -port={0} -PTDevStaffRole={1}{2}{3}", Config.ServerPort, Config.DevStaffRole, Config.OutArg(), Config.RunArgs());

			IEnumerable<UnrealTestRole> Bots = Config.RequireRoles(UnrealTargetRole.EditorGame, System.Math.Clamp(Config.PTBots, 1, 3));
			int BotIndex = 1;
			foreach (UnrealTestRole Bot in Bots)
			{
				Bot.Controllers.Add("PTM1ClientController");
				Bot.CommandLine += string.Format(" -nullrhi -nosound -DisablePlugins=XInputDevice -PTBot={0} -PTServer=127.0.0.1:{1}{2}{3}{4}", BotIndex, Config.ServerPort, Config.LagArgs(), Config.OutArg(), Config.RunArgs());
				++BotIndex;
			}
			return Config;
		}
	}
}
