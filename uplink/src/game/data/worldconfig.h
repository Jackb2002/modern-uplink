#ifndef _included_worldconfig_h
#define _included_worldconfig_h

// WorldConfig.h
// Tunable gameplay constants centralised in one struct.
// Defaults are taken from data.h defines.

#include "game/data/data.h"

struct WorldConfig
{
    // -----------------------------------------------------------------------
    // World population counts (used in WorldGenerator)
    // -----------------------------------------------------------------------

    int numCompanies = NUM_STARTING_COMPANIES;
    int numBanks     = NUM_STARTING_BANKS;
    int numPeople    = NUM_STARTING_PEOPLE;
    int numAgents    = NUM_STARTING_AGENTS;
    int numMissions  = NUM_STARTING_MISSIONS;

    // -----------------------------------------------------------------------
    // Player starting conditions
    // -----------------------------------------------------------------------

    int   playerStartBalance        = PLAYER_START_BALANCE;
    int   playerStartUplinkRating   = PLAYER_START_UPLINKRATING;
    int   playerStartCreditRating   = PLAYER_START_CREDITRATING;
    int   playerStartNeuromancer    = PLAYER_START_NEUROMANCERRATING;
    int   playerStartModemSpeed     = PLAYER_START_MODEMSPEED;
    int   playerStartMemorySize     = PLAYER_START_MEMORYSIZE;

    // -----------------------------------------------------------------------
    // Scheduler event frequencies (minutes)
    // -----------------------------------------------------------------------

    int freqGenerateNewMission = FREQUENCY_GENERATENEWMISSION;
    int freqExpireOldStuff     = FREQUENCY_EXPIREOLDSTUFF;

    int freqCheckSecurityBreaches = FREQUENCY_CHECKFORSECURITYBREACHES;
    int freqCheckMissionDueDates  = FREQUENCY_CHECKMISSIONDUEDATES;
    int freqGiveMissionToNpc      = FREQUENCY_GIVEMISSIONTONPC;
    int freqAddInterestOnLoans    = FREQUENCY_ADDINTERESTONLOANS;

    // -----------------------------------------------------------------------
    // Company generation
    // -----------------------------------------------------------------------

    int companySizeAverage    = COMPANYSIZE_AVERAGE;
    int companySizeRange      = COMPANYSIZE_RANGE;
    int companyGrowthAverage  = COMPANYGROWTH_AVERAGE;
    int companyGrowthRange    = COMPANYGROWTH_RANGE;
    int companyAlignmentAverage = COMPANYALIGNMENT_AVERAGE;
    int companyAlignmentRange   = COMPANYALIGNMENT_RANGE;
    int minCompanySizeMonitor  = MINCOMPANYSIZE_MONITOR;
    int minCompanySizeProxy    = MINCOMPANYSIZE_PROXY;
    int minCompanySizeFirewall = MINCOMPANYSIZE_FIREWALL;
    int maxCompanySizeWarningMail = MAXCOMPANYSIZE_WARNINGMAIL;
    int maxCompanySizeFineable    = MAXCOMPANYSIZE_FINE;

    // -----------------------------------------------------------------------
    // Timings (minutes)
    // -----------------------------------------------------------------------

    int timeToPayLegalFine           = TIME_TOPAYLEGALFINE;
    int timeLegalAction              = TIME_LEGALACTION;
    int timeLegalActionWarning       = TIME_LEGALACTION_WARNING;
    int timeTacticalAction           = TIME_TACTICALACTION;
    int timeTacticalActionWarning    = TIME_TACTICALACTION_WARNING;
    int timeToInstallHardware        = TIME_TOINSTALLHARDWARE;
    int timeToInstallHardwareWarning = TIME_TOINSTALLHARDWARE_WARNING;
    int timeToChangeGateway          = TIME_TOCHANGEGATEWAY;
    int timeToExpireLogs             = TIME_TOEXPIRELOGS;
    int timeToExpireNews             = TIME_TOEXPIRENEWS;
    int timeToExpireMissions         = TIME_TOEXPIREMISSIONS;
    int timeToCoverBankRobbery       = TIME_TOCOVERBANKROBBERY;
    int timeRevelationReproduce      = TIME_REVELATIONREPRODUCE;
    int timeArcBustedWithPlayer      = TIME_ARCBUSTED_WITHPLAYER;
    int timeArcBustedWithoutPlayer   = TIME_ARCBUSTED_WITHOUTPLAYER;
    int timeRequiredDeleteOneLog      = TIMEREQUIRED_DELETEONELOG;       // milliseconds
    int timeRequiredDeleteOneGigaquad = TIMEREQUIRED_DELETEONEGIGAQUAD;  // milliseconds

    // -----------------------------------------------------------------------
    // Task timing (ticks / scale factors)
    // -----------------------------------------------------------------------

    float ticksCopy             = TICKSREQUIRED_COPY;
    float ticksDelete           = TICKSREQUIRED_DELETE;
    float ticksDecrypt          = TICKSREQUIRED_DECRYPT;
    float ticksDefrag           = TICKSREQUIRED_DEFRAG;
    float ticksDictionaryHacker = TICKSREQUIRED_DICTIONARYHACKER;
    float ticksLogDeleter       = TICKSREQUIRED_LOGDELETER;
    float ticksLogUndeleter     = TICKSREQUIRED_LOGUNDELETER;
    float ticksLogModifier      = TICKSREQUIRED_LOGMODIFIER;
    float ticksAnalyseProxy     = TICKSREQUIRED_ANALYSEPROXY;
    float ticksDisableProxy     = TICKSREQUIRED_DISABLEPROXY;
    float ticksAnalyseFirewall  = TICKSREQUIRED_ANALYSEFIREWALL;
    float ticksDisableFirewall  = TICKSREQUIRED_DISABLEFIREWALL;
    float ticksBypassCypher     = TICKSREQUIRED_BYPASSCYPHER;
    float ticksScanLanSystem    = TICKSREQUIRED_SCANLANSYSTEM;
    float ticksScanLanLinks     = TICKSREQUIRED_SCANLANLINKS;
    float ticksSpoofLanSystem   = TICKSREQUIRED_SPOOFLANSYSTEM;
    float ticksForceLanLock     = TICKSREQUIRED_FORCELANLOCK;
    float ticksLanScan          = TICKSREQUIRED_LANSCAN;

    // -----------------------------------------------------------------------
    // Trace speeds (seconds per link; -1 = no trace)
    // -----------------------------------------------------------------------

    float traceVariance                  = TRACESPEED_VARIANCE;
    int   tracePublicAccessServer        = TRACESPEED_PUBLICACCESSSERVER;
    int   traceInternalServicesMachine   = TRACESPEED_INTERNALSERVICESMACHINE;
    int   traceCentralMainframe          = TRACESPEED_CENTRALMAINFRAME;
    int   tracePublicBankServer          = TRACESPEED_PUBLICBANKSERVER;
    int   traceLan                       = TRACESPEED_LAN;
    int   traceUplinkInternalServices    = TRACESPEED_UPLINK_INTERNALSERVICESMACHINE;
    int   traceUplinkTestMachine         = TRACESPEED_UPLINK_TESTMACHINE;
    int   traceUplinkPublicAccess        = TRACESPEED_UPLINK_PUBLICACCESSSERVER;
    int   traceGlobalCriminalDatabase    = TRACESPEED_GLOBALCRIMINALDATABASE;
    int   traceSocialSecurityDatabase    = TRACESPEED_INTERNATIONALSOCIALSECURITYDATABASE;
    int   traceCentralMedicalDatabase    = TRACESPEED_CENTRALMEDICALDATABASE;
    int   traceGlobalIntelligenceAgency  = TRACESPEED_GLOBALINTELLIGENCEAGENCY;
    int   traceAcademicDatabase          = TRACESPEED_INTERNATIONALACADEMICDATABASE;
    int   traceInterNIC                  = TRACESPEED_INTERNIC;
    int   traceStockMarket               = TRACESPEED_STOCKMARKET;
    int   traceProtovision               = TRACESPEED_PROTOVISION;
    float traceModNoAccount              = TRACESPEED_MODIFIER_NOACCOUNT;
    float traceModHasAccount             = TRACESPEED_MODIFIER_HASACCOUNT;
    float traceModAdminAccess            = TRACESPEED_MODIFIER_ADMINACCESS;
    float traceModCentralMainframe       = TRACESPEED_MODIFIER_CENTRALMAINFRAME;
    float traceModBankAdmin              = TRACESPEED_MODIFIER_PUBLICBANKSERVERADMIN;

    // -----------------------------------------------------------------------
    // Hack difficulties (ticks per letter; -1 = unhackable)
    // -----------------------------------------------------------------------

    float hackVariance                  = HACKDIFFICULTY_VARIANCE;
    int   hackPublicAccessServer        = HACKDIFFICULTY_PUBLICACCESSSERVER;
    int   hackInternalServicesMachine   = HACKDIFFICULTY_INTERNALSERVICESMACHINE;
    int   hackCentralMainframe          = HACKDIFFICULTY_CENTRALMAINFRAME;
    int   hackPublicBankServer          = HACKDIFFICULTY_PUBLICBANKSERVER;
    int   hackPublicBankServerAdmin     = HACKDIFFICULTY_PUBLICBANKSERVER_ADMIN;
    int   hackLocalMachine              = HACKDIFFICULTY_LOCALMACHINE;
    int   hackLanTerminal               = HACKDIFFICULTY_LANTERMINAL;
    int   hackLanAuthServer             = HACKDIFFICULTY_LANAUTHENTICATIONSERVER;
    int   hackLanLogServer              = HACKDIFFICULTY_LANLOGSERVER;
    int   hackLanModem                  = HACKDIFFICULTY_LANMODEM;
    int   hackLanMainServer             = HACKDIFFICULTY_LANMAINSERVER;
    int   hackUplinkInternalServices    = HACKDIFFICULTY_UPLINK_INTERNALSERVICESMACHINE;
    int   hackUplinkTestMachine         = HACKDIFFICULTY_UPLINK_TESTMACHINE;
    int   hackUplinkPublicAccess        = HACKDIFFICULTY_UPLINK_PUBLICACCESSSERVER;
    int   hackArcCentralMainframe       = HACKDIFFICULTY_ARCCENTRALMAINFRAME;
    int   hackArunmorCentralMainframe   = HACKDIFFICULTY_ARUNMORCENTRALMAINFRAME;
    int   hackGlobalCriminalDatabase    = HACKDIFFICULTY_GLOBALCRIMINALDATABASE;
    int   hackSocialSecurityDatabase    = HACKDIFFICULTY_INTERNATIONALSOCIALSECURITYDATABASE;
    int   hackCentralMedicalDatabase    = HACKDIFFICULTY_CENTRALMEDICALDATABASE;
    int   hackGlobalIntelligenceAgency  = HACKDIFFICULTY_GLOBALINTELLIGENCEAGENCY;
    int   hackAcademicDatabase          = HACKDIFFICULTY_INTERNATIONALACADEMICDATABASE;
    int   hackInterNIC                  = HACKDIFFICULTY_INTERNIC;
    int   hackStockMarket               = HACKDIFFICULTY_STOCKMARKET;
    int   hackProtovision               = HACKDIFFICULTY_PROTOVISION;
    float hackSecurityModifier[11]      = { 0.0f, 2.0f, 1.5f, 1.2f, 1.0f, 1.0f, 0.9f, 0.7f, 0.5f, 0.5f, 0.5f };

    // -----------------------------------------------------------------------
    // Mission payments (multiplied by difficulty)
    // -----------------------------------------------------------------------

    float missionPaymentVariance  = PAYMENT_MISSION_VARIANCE;
    int   payStealFile            = PAYMENT_MISSION_STEALFILE;
    int   payStealAllFiles        = PAYMENT_MISSION_STEALALLFILES;
    int   payDestroyFile          = PAYMENT_MISSION_DESTROYFILE;
    int   payDestroyAllFiles      = PAYMENT_MISSION_DESTROYALLFILES;
    int   payFindData             = PAYMENT_MISSION_FINDDATA;
    int   payFindDataFinancial    = PAYMENT_MISSION_FINDDATA_FINANCIAL;
    int   payChangeData           = PAYMENT_MISSION_CHANGEDATA;
    int   payChangeDataAcademic   = PAYMENT_MISSION_CHANGEDATA_ACADEMIC;
    int   payChangeDataSocial     = PAYMENT_MISSION_CHANGEDATA_SOCIAL;
    int   payChangeDataCriminal   = PAYMENT_MISSION_CHANGEDATA_CRIMINAL;
    int   payFrameUser            = PAYMENT_MISSION_FRAMEUSER;
    int   payTraceUser            = PAYMENT_MISSION_TRACEUSER;
    int   payChangeAccount        = PAYMENT_MISSION_CHANGEACCOUNT;
    int   payRemoveComputer       = PAYMENT_MISSION_REMOVECOMPUTER;
    int   payRemoveCompany        = PAYMENT_MISSION_REMOVECOMPANY;
    int   payRemoveUser           = PAYMENT_MISSION_REMOVEUSER;
    int   paySpecialBackfire      = PAYMENT_SPECIALMISSION_BACKFIRE;
    int   paySpecialTracer        = PAYMENT_SPECIALMISSION_TRACER;
    int   paySpecialTakeMeToYourLeader = PAYMENT_SPECIALMISSION_TAKEMETOYOURLEADER;
    int   paySpecialArcInfiltration    = PAYMENT_SPECIALMISSION_ARCINFILTRATION;
    int   paySpecialCounterattack      = PAYMENT_SPECIALMISSION_COUNTERATTACK;
    int   paySpecialMaidenFlight       = PAYMENT_SPECIALMISSION_MAIDENFLIGHT;
    int   paySpecialDarwin             = PAYMENT_SPECIALMISSION_DARWIN;
    int   paySpecialSaveItForTheJury   = PAYMENT_SPECIALMISSION_SAVEITFORTHEJURY;
    int   paySpecialShinyHammer        = PAYMENT_SPECIALMISSION_SHINYHAMMER;
    int   paySpecialGrandTour          = PAYMENT_SPECIALMISSION_GRANDTOUR;
    int   paySpecialMole               = PAYMENT_SPECIALMISSION_MOLE;

    // -----------------------------------------------------------------------
    // Mission difficulty
    // -----------------------------------------------------------------------

    int missionDifficultyVariance  = DIFFICULTY_MISSION_VARIANCE;
    int minDiffStealFile           = MINDIFFICULTY_MISSION_STEALFILE;
    int minDiffStealAllFiles       = MINDIFFICULTY_MISSION_STEALALLFILES;
    int minDiffDestroyFile         = MINDIFFICULTY_MISSION_DESTROYFILE;
    int minDiffDestroyAllFiles     = MINDIFFICULTY_MISSION_DESTROYALLFILES;
    int minDiffFindData            = MINDIFFICULTY_MISSION_FINDDATA;
    int minDiffFindDataFinancial   = MINDIFFICULTY_MISSION_FINDDATA_FINANCIAL;
    int minDiffChangeData          = MINDIFFICULTY_MISSION_CHANGEDATA;
    int minDiffChangeDataAcademic  = MINDIFFICULTY_MISSION_CHANGEDATA_ACADEMIC;
    int minDiffChangeDataSocial    = MINDIFFICULTY_MISSION_CHANGEDATA_SOCIAL;
    int minDiffChangeDataCriminal  = MINDIFFICULTY_MISSION_CHANGEDATA_CRIMINAL;
    int minDiffFrameUser           = MINDIFFICULTY_MISSION_FRAMEUSER;
    int minDiffTraceUser           = MINDIFFICULTY_MISSION_TRACEUSER;
    int minDiffTraceUserBankFraud  = MINDIFFICULTY_MISSION_TRACEUSER_BANKFRAUD;
    int minDiffChangeAccount       = MINDIFFICULTY_MISSION_CHANGEACCOUNT;
    int minDiffRemoveComputer      = MINDIFFICULTY_MISSION_REMOVECOMPUTER;
    int minDiffRemoveCompany       = MINDIFFICULTY_MISSION_REMOVECOMPANY;
    int minDiffRemoveUser          = MINDIFFICULTY_MISSION_REMOVEUSER;

    // -----------------------------------------------------------------------
    // Agent & rating thresholds
    // -----------------------------------------------------------------------

    int agentRatingAverage    = AGENT_UPLINKRATINGAVERAGE;
    int agentRatingVariance   = AGENT_UPLINKRATINGVARIANCE;
    int minRatingDeleteLog1   = MINREQUIREDRATING_DELETELOGLEVEL1;
    int minRatingDeleteLog2   = MINREQUIREDRATING_DELETELOGLEVEL2;
    int minRatingDeleteLog3   = MINREQUIREDRATING_DELETELOGLEVEL3;
    int minRatingUndeleteLog1 = MINREQUIREDRATING_UNDELETELOGLEVEL1;
    int minRatingUndeleteLog2 = MINREQUIREDRATING_UNDELETELOGLEVEL2;
    int minRatingUndeleteLog3 = MINREQUIREDRATING_UNDELETELOGLEVEL3;
    int minRatingHackBankServer  = MINREQUIREDRATING_HACKBANKSERVER;
    int minRatingHackGovernment  = MINREQUIREDRATING_HACKGOVERNMENTCOMPUTER;

    // -----------------------------------------------------------------------
    // Economy
    // -----------------------------------------------------------------------

    int   costUplinkPerMonth       = COST_UPLINK_PERMONTH;
    int   costNewGateway           = COST_UPLINK_NEWGATEWAY;
    float gatewayPartExchangeValue = GATEWAY_PARTEXCHANGEVALUE;
    int   smallLoanMax             = SMALLLOAN_MAX;
    float smallLoanInterest        = SMALLLOAN_INTEREST;
    int   mediumLoanMax            = MEDIUMLOAN_MAX;
    float mediumLoanInterest       = MEDIUMLOAN_INTEREST;
    int   largeLoanMax             = LARGELOAN_MAX;
    float largeLoanInterest        = LARGELOAN_INTEREST;

    // -----------------------------------------------------------------------
    // Miscellaneous
    // -----------------------------------------------------------------------

    int percentPeopleWithConvictions    = PERCENTAGE_PEOPLEWITHCONVICTIONS;
    int percentAgentsWithConvictions    = PERCENTAGE_AGENTSWITHCONVICTIONS;
    int probGenerateTraceHackerMission  = PROB_GENERATETRACEHACKERMISSION;
    int revelationReleaseUncontrolled   = REVELATION_RELEASEUNCONTROLLED;

    // -----------------------------------------------------------------------
    // Mission type probabilities per uplink rating [NUM_UPLINKRATINGS]
    // Each row must sum to 100 for every rating level used.
    // -----------------------------------------------------------------------

    int probMissionStealFile    [NUM_UPLINKRATINGS] = { 30, 40, 30, 15,  5, 30, 15, 10,  0,  0,  0,  5,  5,  5,  5,  5,  5 };
    int probMissionDestroyFile  [NUM_UPLINKRATINGS] = { 30, 40, 30, 15, 40, 10, 15,  5,  0,  0,  0,  5,  5,  5,  5,  5,  5 };
    int probMissionChangeData   [NUM_UPLINKRATINGS] = { 25, 15, 25, 60, 40, 30, 20, 15, 15,  5,  0,  5,  5,  5,  5,  5,  5 };
    int probMissionFindData     [NUM_UPLINKRATINGS] = { 15,  5, 15, 10, 15, 30, 15, 15,  5,  0,  0,  5,  5,  5,  5,  5,  5 };
    int probMissionRemoveComputer[NUM_UPLINKRATINGS]= {  0,  0,  0,  0,  0,  0, 35, 25, 20,  5, 10, 20, 20, 20, 20, 20, 20 };
    int probMissionChangeAccount[NUM_UPLINKRATINGS] = {  0,  0,  0,  0,  0,  0,  0, 30, 20, 25, 30, 20, 20, 20, 20, 20, 20 };
    int probMissionRemoveUser   [NUM_UPLINKRATINGS] = {  0,  0,  0,  0,  0,  0,  0,  0, 40, 25, 30, 20, 20, 20, 20, 20, 20 };
    int probMissionFrameUser    [NUM_UPLINKRATINGS] = {  0,  0,  0,  0,  0,  0,  0,  0,  0, 40, 30, 20, 20, 20, 20, 20, 20 };
    int probMissionRemoveCompany[NUM_UPLINKRATINGS] = {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0 };
    int probMissionSpecial      [NUM_UPLINKRATINGS] = {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0 };
    int probMissionTraceUser    [NUM_UPLINKRATINGS] = {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0 };
};

extern WorldConfig g_WorldConfig;

// Loading and saving. The file is plain text, one "key = value" per line,
// arrays as comma-separated values, '#' starts a comment. Keys are the
// member names above. Missing keys keep their compiled-in defaults.

#define WORLDCONFIG_FILENAME "worldconfig.txt"

// Overlays values from the file onto config. Returns false if the file
// could not be opened (config is left untouched).
bool LoadWorldConfig ( WorldConfig &config, const char *filename );

// Writes every value in config to filename. Returns false on failure.
bool SaveWorldConfig ( const WorldConfig &config, const char *filename );

// Loads WORLDCONFIG_FILENAME from the app directory, then from each enabled
// mod in load order, then from the user directory, so a copy in the user
// directory overrides everything else.
void LoadWorldConfigFiles ();

#endif // _included_worldconfig_h
