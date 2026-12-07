// WorldConfig.cpp
// Loads and saves the tunable gameplay constants in WorldConfig from a
// plain text file, so they can be changed without recompiling.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>

#include "game/data/worldconfig.h"

#include "app/app.h"
#include "app/globals.h"
#include "app/modloader.h"

WorldConfig g_WorldConfig;

namespace
{

enum WorldConfigFieldType
{
    WC_TYPE_SECTION,
    WC_TYPE_INT,
    WC_TYPE_FLOAT
};

struct WorldConfigField
{
    const char *name;           // key, or section title for WC_TYPE_SECTION
    WorldConfigFieldType type;
    size_t offset;
    int count;                  // 1 for scalars, array length for arrays
};

#define WC_SECTION(title)    { title, WC_TYPE_SECTION, 0, 0 }
#define WC_INT(m)            { #m, WC_TYPE_INT,   offsetof ( WorldConfig, m ), 1 }
#define WC_FLOAT(m)          { #m, WC_TYPE_FLOAT, offsetof ( WorldConfig, m ), 1 }
#define WC_INT_ARRAY(m)      { #m, WC_TYPE_INT,   offsetof ( WorldConfig, m ), (int) ( sizeof ( ((WorldConfig *) 0)->m ) / sizeof ( int ) ) }
#define WC_FLOAT_ARRAY(m)    { #m, WC_TYPE_FLOAT, offsetof ( WorldConfig, m ), (int) ( sizeof ( ((WorldConfig *) 0)->m ) / sizeof ( float ) ) }

const WorldConfigField worldConfigFields [] =
{
    WC_SECTION ( "World population counts (used in WorldGenerator)" ),
    WC_INT ( numCompanies ),
    WC_INT ( numBanks ),
    WC_INT ( numPeople ),
    WC_INT ( numAgents ),
    WC_INT ( numMissions ),
    WC_SECTION ( "Player starting conditions" ),
    WC_INT ( playerStartBalance ),
    WC_INT ( playerStartUplinkRating ),
    WC_INT ( playerStartCreditRating ),
    WC_INT ( playerStartNeuromancer ),
    WC_INT ( playerStartModemSpeed ),
    WC_INT ( playerStartMemorySize ),
    WC_SECTION ( "Scheduler event frequencies (minutes)" ),
    WC_INT ( freqGenerateNewMission ),
    WC_INT ( freqExpireOldStuff ),
    WC_INT ( freqCheckSecurityBreaches ),
    WC_INT ( freqCheckMissionDueDates ),
    WC_INT ( freqGiveMissionToNpc ),
    WC_INT ( freqAddInterestOnLoans ),
    WC_SECTION ( "Company generation" ),
    WC_INT ( companySizeAverage ),
    WC_INT ( companySizeRange ),
    WC_INT ( companyGrowthAverage ),
    WC_INT ( companyGrowthRange ),
    WC_INT ( companyAlignmentAverage ),
    WC_INT ( companyAlignmentRange ),
    WC_INT ( minCompanySizeMonitor ),
    WC_INT ( minCompanySizeProxy ),
    WC_INT ( minCompanySizeFirewall ),
    WC_INT ( maxCompanySizeWarningMail ),
    WC_INT ( maxCompanySizeFineable ),
    WC_SECTION ( "Timings (minutes)" ),
    WC_INT ( timeToPayLegalFine ),
    WC_INT ( timeLegalAction ),
    WC_INT ( timeLegalActionWarning ),
    WC_INT ( timeTacticalAction ),
    WC_INT ( timeTacticalActionWarning ),
    WC_INT ( timeToInstallHardware ),
    WC_INT ( timeToInstallHardwareWarning ),
    WC_INT ( timeToChangeGateway ),
    WC_INT ( timeToExpireLogs ),
    WC_INT ( timeToExpireNews ),
    WC_INT ( timeToExpireMissions ),
    WC_INT ( timeToCoverBankRobbery ),
    WC_INT ( timeRevelationReproduce ),
    WC_INT ( timeArcBustedWithPlayer ),
    WC_INT ( timeArcBustedWithoutPlayer ),
    WC_INT ( timeRequiredDeleteOneLog ),
    WC_INT ( timeRequiredDeleteOneGigaquad ),
    WC_SECTION ( "Task timing (ticks / scale factors)" ),
    WC_FLOAT ( ticksCopy ),
    WC_FLOAT ( ticksDelete ),
    WC_FLOAT ( ticksDecrypt ),
    WC_FLOAT ( ticksDefrag ),
    WC_FLOAT ( ticksDictionaryHacker ),
    WC_FLOAT ( ticksLogDeleter ),
    WC_FLOAT ( ticksLogUndeleter ),
    WC_FLOAT ( ticksLogModifier ),
    WC_FLOAT ( ticksAnalyseProxy ),
    WC_FLOAT ( ticksDisableProxy ),
    WC_FLOAT ( ticksAnalyseFirewall ),
    WC_FLOAT ( ticksDisableFirewall ),
    WC_FLOAT ( ticksBypassCypher ),
    WC_FLOAT ( ticksScanLanSystem ),
    WC_FLOAT ( ticksScanLanLinks ),
    WC_FLOAT ( ticksSpoofLanSystem ),
    WC_FLOAT ( ticksForceLanLock ),
    WC_FLOAT ( ticksLanScan ),
    WC_SECTION ( "Trace speeds (seconds per link; -1 = no trace)" ),
    WC_FLOAT ( traceVariance ),
    WC_INT ( tracePublicAccessServer ),
    WC_INT ( traceInternalServicesMachine ),
    WC_INT ( traceCentralMainframe ),
    WC_INT ( tracePublicBankServer ),
    WC_INT ( traceLan ),
    WC_INT ( traceUplinkInternalServices ),
    WC_INT ( traceUplinkTestMachine ),
    WC_INT ( traceUplinkPublicAccess ),
    WC_INT ( traceGlobalCriminalDatabase ),
    WC_INT ( traceSocialSecurityDatabase ),
    WC_INT ( traceCentralMedicalDatabase ),
    WC_INT ( traceGlobalIntelligenceAgency ),
    WC_INT ( traceAcademicDatabase ),
    WC_INT ( traceInterNIC ),
    WC_INT ( traceStockMarket ),
    WC_INT ( traceProtovision ),
    WC_FLOAT ( traceModNoAccount ),
    WC_FLOAT ( traceModHasAccount ),
    WC_FLOAT ( traceModAdminAccess ),
    WC_FLOAT ( traceModCentralMainframe ),
    WC_FLOAT ( traceModBankAdmin ),
    WC_SECTION ( "Hack difficulties (ticks per letter; -1 = unhackable)" ),
    WC_FLOAT ( hackVariance ),
    WC_INT ( hackPublicAccessServer ),
    WC_INT ( hackInternalServicesMachine ),
    WC_INT ( hackCentralMainframe ),
    WC_INT ( hackPublicBankServer ),
    WC_INT ( hackPublicBankServerAdmin ),
    WC_INT ( hackLocalMachine ),
    WC_INT ( hackLanTerminal ),
    WC_INT ( hackLanAuthServer ),
    WC_INT ( hackLanLogServer ),
    WC_INT ( hackLanModem ),
    WC_INT ( hackLanMainServer ),
    WC_INT ( hackUplinkInternalServices ),
    WC_INT ( hackUplinkTestMachine ),
    WC_INT ( hackUplinkPublicAccess ),
    WC_INT ( hackArcCentralMainframe ),
    WC_INT ( hackArunmorCentralMainframe ),
    WC_INT ( hackGlobalCriminalDatabase ),
    WC_INT ( hackSocialSecurityDatabase ),
    WC_INT ( hackCentralMedicalDatabase ),
    WC_INT ( hackGlobalIntelligenceAgency ),
    WC_INT ( hackAcademicDatabase ),
    WC_INT ( hackInterNIC ),
    WC_INT ( hackStockMarket ),
    WC_INT ( hackProtovision ),
    WC_FLOAT_ARRAY ( hackSecurityModifier ),
    WC_SECTION ( "Mission payments (multiplied by difficulty)" ),
    WC_FLOAT ( missionPaymentVariance ),
    WC_INT ( payStealFile ),
    WC_INT ( payStealAllFiles ),
    WC_INT ( payDestroyFile ),
    WC_INT ( payDestroyAllFiles ),
    WC_INT ( payFindData ),
    WC_INT ( payFindDataFinancial ),
    WC_INT ( payChangeData ),
    WC_INT ( payChangeDataAcademic ),
    WC_INT ( payChangeDataSocial ),
    WC_INT ( payChangeDataCriminal ),
    WC_INT ( payFrameUser ),
    WC_INT ( payTraceUser ),
    WC_INT ( payChangeAccount ),
    WC_INT ( payRemoveComputer ),
    WC_INT ( payRemoveCompany ),
    WC_INT ( payRemoveUser ),
    WC_INT ( paySpecialBackfire ),
    WC_INT ( paySpecialTracer ),
    WC_INT ( paySpecialTakeMeToYourLeader ),
    WC_INT ( paySpecialArcInfiltration ),
    WC_INT ( paySpecialCounterattack ),
    WC_INT ( paySpecialMaidenFlight ),
    WC_INT ( paySpecialDarwin ),
    WC_INT ( paySpecialSaveItForTheJury ),
    WC_INT ( paySpecialShinyHammer ),
    WC_INT ( paySpecialGrandTour ),
    WC_INT ( paySpecialMole ),
    WC_SECTION ( "Mission difficulty" ),
    WC_INT ( missionDifficultyVariance ),
    WC_INT ( minDiffStealFile ),
    WC_INT ( minDiffStealAllFiles ),
    WC_INT ( minDiffDestroyFile ),
    WC_INT ( minDiffDestroyAllFiles ),
    WC_INT ( minDiffFindData ),
    WC_INT ( minDiffFindDataFinancial ),
    WC_INT ( minDiffChangeData ),
    WC_INT ( minDiffChangeDataAcademic ),
    WC_INT ( minDiffChangeDataSocial ),
    WC_INT ( minDiffChangeDataCriminal ),
    WC_INT ( minDiffFrameUser ),
    WC_INT ( minDiffTraceUser ),
    WC_INT ( minDiffTraceUserBankFraud ),
    WC_INT ( minDiffChangeAccount ),
    WC_INT ( minDiffRemoveComputer ),
    WC_INT ( minDiffRemoveCompany ),
    WC_INT ( minDiffRemoveUser ),
    WC_SECTION ( "Agent & rating thresholds" ),
    WC_INT ( agentRatingAverage ),
    WC_INT ( agentRatingVariance ),
    WC_INT ( minRatingDeleteLog1 ),
    WC_INT ( minRatingDeleteLog2 ),
    WC_INT ( minRatingDeleteLog3 ),
    WC_INT ( minRatingUndeleteLog1 ),
    WC_INT ( minRatingUndeleteLog2 ),
    WC_INT ( minRatingUndeleteLog3 ),
    WC_INT ( minRatingHackBankServer ),
    WC_INT ( minRatingHackGovernment ),
    WC_SECTION ( "Economy" ),
    WC_INT ( costUplinkPerMonth ),
    WC_INT ( costNewGateway ),
    WC_FLOAT ( gatewayPartExchangeValue ),
    WC_INT ( smallLoanMax ),
    WC_FLOAT ( smallLoanInterest ),
    WC_INT ( mediumLoanMax ),
    WC_FLOAT ( mediumLoanInterest ),
    WC_INT ( largeLoanMax ),
    WC_FLOAT ( largeLoanInterest ),
    WC_SECTION ( "Miscellaneous" ),
    WC_INT ( percentPeopleWithConvictions ),
    WC_INT ( percentAgentsWithConvictions ),
    WC_INT ( probGenerateTraceHackerMission ),
    WC_INT ( revelationReleaseUncontrolled ),
    WC_SECTION ( "Mission type chances per uplink rating 0-16 (each rating must sum to 100)" ),
    WC_INT_ARRAY ( probMissionStealFile ),
    WC_INT_ARRAY ( probMissionDestroyFile ),
    WC_INT_ARRAY ( probMissionChangeData ),
    WC_INT_ARRAY ( probMissionFindData ),
    WC_INT_ARRAY ( probMissionRemoveComputer ),
    WC_INT_ARRAY ( probMissionChangeAccount ),
    WC_INT_ARRAY ( probMissionRemoveUser ),
    WC_INT_ARRAY ( probMissionFrameUser ),
    WC_INT_ARRAY ( probMissionRemoveCompany ),
    WC_INT_ARRAY ( probMissionSpecial ),
    WC_INT_ARRAY ( probMissionTraceUser ),
};

#undef WC_SECTION
#undef WC_INT
#undef WC_FLOAT
#undef WC_INT_ARRAY
#undef WC_FLOAT_ARRAY

const int numWorldConfigFields = (int) ( sizeof ( worldConfigFields ) / sizeof ( worldConfigFields[0] ) );

const WorldConfigField *FindField ( const char *name )
{
    for ( int i = 0; i < numWorldConfigFields; ++i )
        if ( worldConfigFields[i].type != WC_TYPE_SECTION && strcmp ( worldConfigFields[i].name, name ) == 0 )
            return &worldConfigFields[i];
    return NULL;
}

char *Trim ( char *s )
{
    while ( *s && isspace ( (unsigned char) *s ) ) ++s;
    char *end = s + strlen ( s );
    while ( end > s && isspace ( (unsigned char) end[-1] ) ) --end;
    *end = '\0';
    return s;
}

// Parses up to field.count comma-separated values into a temporary buffer and
// only writes them to config if every value parsed. Returns the number of values
// written, or -1 on a parse error.
int ParseValues ( WorldConfig &config, const WorldConfigField &field, char *value )
{
    const int maxValues = 32;
    int ints [maxValues];
    float floats [maxValues];
    int n = 0;

    char *token = value;
    while ( token ) {
        char *comma = strchr ( token, ',' );
        if ( comma ) *comma = '\0';
        char *text = Trim ( token );

        if ( n >= field.count || n >= maxValues ) return -1;
        if ( *text == '\0' ) return -1;

        char *end = NULL;
        if ( field.type == WC_TYPE_INT ) {
            long v = strtol ( text, &end, 10 );
            ints[n] = (int) v;
        }
        else {
            double v = strtod ( text, &end );
            floats[n] = (float) v;
        }
        if ( !end || *Trim ( end ) != '\0' ) return -1;

        ++n;
        token = comma ? comma + 1 : NULL;
    }

    char *base = (char *) &config + field.offset;
    for ( int i = 0; i < n; ++i ) {
        if ( field.type == WC_TYPE_INT ) ((int *) base)[i] = ints[i];
        else                             ((float *) base)[i] = floats[i];
    }
    return n;
}

}

bool LoadWorldConfig ( WorldConfig &config, const char *filename )
{
    FILE *file = fopen ( filename, "r" );
    if ( !file ) return false;

    char line [1024];
    int lineNumber = 0;
    int numSet = 0;

    while ( fgets ( line, sizeof ( line ), file ) ) {
        ++lineNumber;

        char *comment = strchr ( line, '#' );
        if ( comment ) *comment = '\0';

        char *text = Trim ( line );
        if ( *text == '\0' ) continue;

        char *equals = strchr ( text, '=' );
        if ( !equals ) {
            printf ( "WorldConfig: %s:%d: expected 'key = value'\n", filename, lineNumber );
            continue;
        }
        *equals = '\0';
        char *key = Trim ( text );
        char *value = Trim ( equals + 1 );

        const WorldConfigField *field = FindField ( key );
        if ( !field ) {
            printf ( "WorldConfig: %s:%d: unknown key '%s'\n", filename, lineNumber, key );
            continue;
        }

        int n = ParseValues ( config, *field, value );
        if ( n < 0 ) {
            printf ( "WorldConfig: %s:%d: bad value for '%s' (expected %d %s value%s)\n",
                     filename, lineNumber, key, field->count,
                     field->type == WC_TYPE_INT ? "integer" : "number",
                     field->count == 1 ? "" : "s" );
            continue;
        }
        if ( n < field->count )
            printf ( "WorldConfig: %s:%d: '%s' has %d of %d values, the rest keep their defaults\n",
                     filename, lineNumber, key, n, field->count );
        ++numSet;
    }

    fclose ( file );
    printf ( "WorldConfig: loaded %d value%s from %s\n", numSet, numSet == 1 ? "" : "s", filename );
    return true;
}

bool SaveWorldConfig ( const WorldConfig &config, const char *filename )
{
    FILE *file = fopen ( filename, "w" );
    if ( !file ) return false;

    fprintf ( file, "# Uplink world configuration\n" );
    fprintf ( file, "#\n" );
    fprintf ( file, "# Tunable gameplay constants, read at startup. One 'key = value' per line,\n" );
    fprintf ( file, "# lists are comma-separated, and '#' starts a comment. Any key that is\n" );
    fprintf ( file, "# missing or invalid keeps its built-in default, so you can delete\n" );
    fprintf ( file, "# everything you don't want to change.\n" );
    fprintf ( file, "#\n" );
    fprintf ( file, "# The game reads this file from its own folder, then a worldconfig.txt in\n" );
    fprintf ( file, "# each enabled mod (see MODDING.md), then a copy in your user folder (where\n" );
    fprintf ( file, "# saves and debug.log live), each on top of the last.\n" );
    fprintf ( file, "# Most values only affect newly generated worlds or newly created events.\n" );

    const char *base = (const char *) &config;
    for ( int i = 0; i < numWorldConfigFields; ++i ) {
        const WorldConfigField &field = worldConfigFields[i];
        if ( field.type == WC_TYPE_SECTION ) {
            fprintf ( file, "\n# %s\n\n", field.name );
            continue;
        }
        fprintf ( file, "%s = ", field.name );
        for ( int j = 0; j < field.count; ++j ) {
            if ( j > 0 ) fprintf ( file, ", " );
            if ( field.type == WC_TYPE_INT ) fprintf ( file, "%d", ((const int *) ( base + field.offset ))[j] );
            else                             fprintf ( file, "%g", ((const float *) ( base + field.offset ))[j] );
        }
        fprintf ( file, "\n" );
    }

    bool ok = ( ferror ( file ) == 0 );
    if ( fclose ( file ) != 0 ) ok = false;
    return ok;
}

void LoadWorldConfigFiles ()
{
    char filename [SIZE_APP_PATH + 64];

    UplinkSnprintf ( filename, sizeof ( filename ), "%s%s", app->path, WORLDCONFIG_FILENAME );
    if ( !LoadWorldConfig ( g_WorldConfig, filename ) )
        printf ( "WorldConfig: %s not found, using built-in defaults\n", filename );

    for ( int i = 0; i < GetNumMods (); ++i )
        if ( GetModFilePath ( i, WORLDCONFIG_FILENAME, filename, sizeof ( filename ) ) )
            LoadWorldConfig ( g_WorldConfig, filename );

    UplinkSnprintf ( filename, sizeof ( filename ), "%s%s", app->userpath, WORLDCONFIG_FILENAME );
    LoadWorldConfig ( g_WorldConfig, filename );
}
