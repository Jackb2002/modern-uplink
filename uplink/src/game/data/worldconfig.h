
/*
    WorldConfig — tunable world-generation constants
    =================================================

    All the knobs for world population and player starting conditions
    live here instead of scattered through data.h as #defines.

    The global g_WorldConfig is initialised to the original defaults.
    Modify it at startup (before WorldGenerator::GenerateAll) to change
    world size without recompiling.

    Example (custom game mode with a larger world):

        g_WorldConfig.numCompanies = 60;
        g_WorldConfig.numPeople    = 100;

*/

#ifndef _included_worldconfig_h
#define _included_worldconfig_h

#include "game/data/data.h"

struct WorldConfig
{
    // -----------------------------------------------------------------------
    // World population (number of entities created at new-game)

    int numCompanies = NUM_STARTING_COMPANIES;
    int numBanks     = NUM_STARTING_BANKS;
    int numPeople    = NUM_STARTING_PEOPLE;
    int numAgents    = NUM_STARTING_AGENTS;
    int numMissions  = NUM_STARTING_MISSIONS;

    // -----------------------------------------------------------------------
    // Player starting conditions

    int   playerStartBalance      = PLAYER_START_BALANCE;
    int   playerStartUplinkRating = PLAYER_START_UPLINKRATING;
    int   playerStartCreditRating = PLAYER_START_CREDITRATING;
    int   playerStartNeuromancer  = PLAYER_START_NEUROMANCERRATING;
    int   playerStartModemSpeed   = PLAYER_START_MODEMSPEED;
    int   playerStartMemorySize   = PLAYER_START_MEMORYSIZE;

    // -----------------------------------------------------------------------
    // Event frequencies (minutes)

    int freqGenerateNewMission  = FREQUENCY_GENERATENEWMISSION;
    int freqExpireOldStuff      = FREQUENCY_EXPIREOLDSTUFF;
};

extern WorldConfig g_WorldConfig;

#endif
