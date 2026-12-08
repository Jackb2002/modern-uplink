
#include "app/app.h"
#include "app/globals.h"
#include "app/opengl.h"

#include "game/game.h"

#include "world/world.h"
#include "world/player.h"
#include "world/computer/securitysystem.h"

// === Include all Task objects here ==========================================

#include "interface/taskmanager/passwordbreaker.h"
#include "interface/taskmanager/dictionaryhacker.h"
#include "interface/taskmanager/tracetracker.h"
#include "interface/taskmanager/filecopier.h"
#include "interface/taskmanager/filedeleter.h"
#include "interface/taskmanager/defrag.h"
#include "interface/taskmanager/logdeleter.h"
#include "interface/taskmanager/logundeleter.h"
#include "interface/taskmanager/logmodifier.h"
#include "interface/taskmanager/decrypter.h"
#include "interface/taskmanager/iplookup.h"
#include "interface/taskmanager/gatewaynuke.h"
#include "interface/taskmanager/motionsensor.h"
#include "interface/taskmanager/proxydisable.h"
#include "interface/taskmanager/firewalldisable.h"
#include "interface/taskmanager/securitybypass.h"
#include "interface/taskmanager/ipprobe.h"
#include "interface/taskmanager/revelation.h"
#include "interface/taskmanager/tutorial.h"
#include "interface/taskmanager/decypher.h"
#include "interface/taskmanager/voiceanalyser.h"
#include "interface/taskmanager/revelationtracker.h"
#include "interface/taskmanager/uplinkagentlist.h"
#include "interface/taskmanager/faith.h"
#include "interface/taskmanager/lanscan.h"
#include "interface/taskmanager/lanprobe.h"
#include "interface/taskmanager/lanspoof.h"
#include "interface/taskmanager/lanforce.h"

// ============================================================================


#include "interface/interface.h"
#include "interface/remoteinterface/remoteinterface.h"
#include "interface/taskmanager/taskmanager.h"

#include "game/data/softwareregistry.h"

#include "mmgr.h"


// ============================================================================
// Built-in software tasks. Each name here must match its entry in
// SOFTWARE_UPGRADES (game/data/data.cpp). Mods register more through
// SoftwareRegistry::SetTaskFactory.

template <class T>
static UplinkTask *CreateBuiltinTask ( const char *name, float version, void *userdata )
{
	return new T ();
}

static UplinkTask *CreateSecurityBypass ( const char *name, float version, void *userdata )
{
	return new SecurityBypass ( (int) (size_t) userdata );
}

void RegisterBuiltinSoftwareTasks ()
{

	struct Builtin { const char *name; SoftwareTaskFactory factory; void *userdata; bool followmouse; };

	const Builtin builtins [] = {
		{ "Password_Breaker",   CreateBuiltinTask<PasswordBreaker>,   NULL, false },
		{ "Dictionary_Hacker",  CreateBuiltinTask<DictionaryHacker>,  NULL, false },
		{ "Trace_Tracker",      CreateBuiltinTask<TraceTracker>,      NULL, false },
		{ "File_Copier",        CreateBuiltinTask<FileCopier>,        NULL, true  },
		{ "File_Deleter",       CreateBuiltinTask<FileDeleter>,       NULL, true  },
		{ "Defrag",             CreateBuiltinTask<Defrag>,            NULL, false },
		{ "Log_Deleter",        CreateBuiltinTask<LogDeleter>,        NULL, true  },
		{ "Log_UnDeleter",      CreateBuiltinTask<LogUnDeleter>,      NULL, true  },
		{ "Log_Modifier",       CreateBuiltinTask<LogModifier>,       NULL, true  },
		{ "Decrypter",          CreateBuiltinTask<Decrypter>,         NULL, true  },
		{ "IP_Lookup",          CreateBuiltinTask<IPLookup>,          NULL, false },
		{ "Gateway_Nuke",       CreateBuiltinTask<GatewayNuke>,       NULL, false },
		{ "Motion_Sensor",      CreateBuiltinTask<MotionSensor>,      NULL, false },
		{ "Proxy_Disable",      CreateBuiltinTask<ProxyDisable>,      NULL, false },
		{ "Firewall_Disable",   CreateBuiltinTask<FirewallDisable>,   NULL, false },
		{ "IP_Probe",           CreateBuiltinTask<IPProbe>,           NULL, false },
		{ "Proxy_Bypass",       CreateSecurityBypass, (void *) (size_t) SECURITY_TYPE_PROXY,      true },
		{ "Firewall_Bypass",    CreateSecurityBypass, (void *) (size_t) SECURITY_TYPE_FIREWALL,   true },
		{ "Encryption_Bypass",  CreateSecurityBypass, (void *) (size_t) SECURITY_TYPE_ENCRYPTION, true },
		{ "Monitor_Bypass",     CreateSecurityBypass, (void *) (size_t) SECURITY_TYPE_MONITOR,    true },
		{ "Revelation",         CreateBuiltinTask<Revelation>,        NULL, false },
		{ "Tutorial",           CreateBuiltinTask<Tutorial>,          NULL, false },
		{ "Decypher",           CreateBuiltinTask<Decypher>,          NULL, true  },
		{ "Voice_Analyser",     CreateBuiltinTask<VoiceAnalyser>,     NULL, false },
		{ "Revelation_Tracker", CreateBuiltinTask<RevelationTracker>, NULL, true  },
		{ "Uplink_Agent_List",  CreateBuiltinTask<UplinkAgentList>,   NULL, false },
		{ "Faith",              CreateBuiltinTask<Faith>,             NULL, false },
		{ "LAN_Scan",           CreateBuiltinTask<LanScan>,           NULL, false },
		{ "LAN_Probe",          CreateBuiltinTask<LanProbe>,          NULL, true  },
		{ "LAN_Spoof",          CreateBuiltinTask<LanSpoof>,          NULL, true  },
		{ "LAN_Force",          CreateBuiltinTask<LanForce>,          NULL, true  },
	};

	for ( size_t i = 0; i < sizeof ( builtins ) / sizeof ( builtins [0] ); ++i )
		SoftwareRegistry::SetTaskFactory ( builtins [i].name, builtins [i].factory,
		                                   builtins [i].userdata, builtins [i].followmouse );

}



TaskManager::TaskManager ()
{
	
	SvbReset ();

	targetprogram = -1;
	targetprogramreason = 0;
	lasttargetprogram = -1;
	programtarget = NULL;
	lastcycle = 0;

}

TaskManager::~TaskManager ()
{
}


void TaskManager::RunSoftware ( char *name, float version )
{

	// Create the new task (see game/data/softwareregistry.h)

	bool followmouse = false;
	UplinkTask *task = SoftwareRegistry::CreateTask ( name, version, &followmouse );

	if ( !task ) {
		printf ( "Task Manager warning : Called RunSoftware, name not recognised '%s'\n", name );
		return;
	}

	if ( followmouse )
		task->SetFollowMouse ( true );

	// Run the new task

	task->SetVersion ( version );
	int pid = SvbRegisterTask ( name, task );
	SetTargetProgram ( pid );

}


void TaskManager::SetProgramTarget ( UplinkObject *newprogramtarget, char *targetstring, int targetint )
{

	programtarget = newprogramtarget;

	if ( programtarget && (targetprogram != -1) ) {

		// Link the program to the target
		UplinkTask *task = (UplinkTask *) SvbGetTask ( targetprogram );

		if ( task )
			task->SetTarget ( programtarget, targetstring, targetint );

		targetprogramreason = 1;
		lasttargetprogram = targetprogram;
		targetprogram = -1;
		programtarget = NULL;

	}

}

void TaskManager::SetTargetProgram ( int newtargetprogram )
{

	if ( newtargetprogram != -1 )
		targetprogramreason = 0;
	lasttargetprogram = targetprogram;
	targetprogram = newtargetprogram;

}

bool TaskManager::IsTargetProgramLast ( int newtargetprogram )
{

	return ( targetprogramreason != 0 && targetprogram == -1 && newtargetprogram == lasttargetprogram );

}

UplinkTask *TaskManager::GetTargetProgram ()
{

	if ( targetprogram != -1 ) {
		UplinkTask *task = (UplinkTask *) SvbGetTask ( targetprogram );
		return task;
	}
	else 
        return NULL;

}

char *TaskManager::GetTargetProgramName ()
{
    
    if ( targetprogram != -1 ) {
        
        TaskWrapper *tw = SvbGetTaskWrapper ( targetprogram );
        UplinkAssert (tw);

        return tw->name;

    }
    else 
        return NULL;

}

bool TaskManager::Load ( FILE *file )
{
	
	LoadID ( file );
	LoadID_END ( file );

	return true;

}

void TaskManager::Save ( FILE *file )
{

	SaveID ( file );
	SaveID_END ( file );

}

void TaskManager::Print ()
{

	printf ( "Task Manager \n" );

}

void TaskManager::Update ()
{

	int numcyclespersecond = 10;

	//
	// Cycle a few times a second
	//

	int timesincelastcycle = (int) ( EclGetAccurateTime () - lastcycle );

	if ( timesincelastcycle >= 1000 / numcyclespersecond ) {

		int cpuspeed = game->GetWorld ()->GetPlayer ()->gateway.GetCPUSpeed ();
		cpuspeed /= numcyclespersecond;
		
		SvbCycle ( cpuspeed );

		lastcycle = (int) EclGetAccurateTime ();

	}
	
	//
	// Move the current software app to the mouse position
	//

	UplinkTask *task = GetTargetProgram ();
	if ( task && task->followmouse )
		task->MoveTo ( get_mouseX () + 3, get_mouseY (), 0 );

}

char *TaskManager::GetID ()
{

	return "TASKMAN";

}

