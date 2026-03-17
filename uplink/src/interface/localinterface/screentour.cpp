
/*

    Screen Tour
    Cycles through every local interface screen, takes a screenshot of each,
    and saves them to the user data directory.

    Used to visually verify rendering across refactors (e.g. OpenGL -> SDL_Renderer).

    Trigger: "Screen Tour" button in the cheat menu (F1 with debugger attached).

*/

#include <stdio.h>

#include "gucci.h"

#include "app/app.h"
#include "app/globals.h"
#include "app/miscutils.h"

#include "game/game.h"

#include "interface/interface.h"
#include "interface/localinterface/localinterface.h"

#include "world/world.h"
#include "world/player.h"

#include "interface/localinterface/screentour.h"

#include "mmgr.h"


// ============================================================================
// Screen list

struct TourScreen {
    int         code;
    int         index;
    const char *name;
};

static const TourScreen TOUR_SCREENS[] = {
    { SCREEN_HW,       -1, "hw"       },
    { SCREEN_MEMORY,   -1, "memory"   },
    { SCREEN_STATUS,   -1, "status"   },
    { SCREEN_FINANCE,  -1, "finance"  },
    { SCREEN_ANALYSER, -1, "analyser" },
    { SCREEN_EMAIL,     0, "email"    },   // index 0 = first message; safe if none (falls back to SCREEN_NONE)
    { SCREEN_MISSION,   0, "mission"  },   // index 0 = first mission; safe if none
    { SCREEN_SENDMAIL, -1, "sendmail" },
    { SCREEN_EVTQUEUE, -1, "evtqueue" },
    { SCREEN_IRC,      -1, "irc"      },
    { SCREEN_CHEATS,   -1, "cheats"   },
};

static const int NUM_TOUR_SCREENS = sizeof(TOUR_SCREENS) / sizeof(TOUR_SCREENS[0]);
static const int TOUR_DELAY_MS    = 1500;


// ============================================================================
// State

static bool s_running    = false;
static int  s_index      = 0;
static int  s_savedCount = 0;


// ============================================================================

static void TourStep ( int unused );

static void SaveScreenshot ( int step, const TourScreen &ts )
{
    char path [512];
    UplinkSnprintf ( path, sizeof(path), "%sscreentour_%02d_%s.bmp",
                     app->userpath, step, ts.name );
    GciSaveScreenshot ( path );
    printf ( "ScreenTour: [%d/%d] saved %s\n", step + 1, NUM_TOUR_SCREENS, path );
    ++s_savedCount;
}

// Called by GciTimerFunc after TOUR_DELAY_MS.
// By this point the current screen has been rendered at least once.
static void TourStep ( int unused )
{
    if ( !s_running ) return;
    if ( !game->IsRunning () ) { s_running = false; return; }

    SaveScreenshot ( s_index, TOUR_SCREENS[s_index] );

    ++s_index;

    if ( s_index >= NUM_TOUR_SCREENS ) {
        s_running = false;
        game->GetInterface ()->GetLocalInterface ()->RunScreen ( SCREEN_NONE );
        printf ( "ScreenTour: done — %d/%d screenshots in %s\n",
                 s_savedCount, NUM_TOUR_SCREENS, app->userpath );
        return;
    }

    game->GetInterface ()->GetLocalInterface ()->RunScreen (
        TOUR_SCREENS[s_index].code,
        TOUR_SCREENS[s_index].index );

    GciTimerFunc ( TOUR_DELAY_MS, TourStep, 0 );
}


// ============================================================================
// Public API

void ScreenTour_Start ()
{
    if ( s_running ) return;
    if ( !game->IsRunning () ) return;

    s_running    = true;
    s_index      = 0;
    s_savedCount = 0;

    printf ( "ScreenTour: starting — %d screens -> %s\n",
             NUM_TOUR_SCREENS, app->userpath );

    game->GetInterface ()->GetLocalInterface ()->RunScreen (
        TOUR_SCREENS[0].code,
        TOUR_SCREENS[0].index );

    GciTimerFunc ( TOUR_DELAY_MS, TourStep, 0 );
}

bool ScreenTour_IsRunning ()
{
    return s_running;
}
