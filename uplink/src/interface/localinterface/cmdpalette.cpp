
#ifdef WIN32
#include <windows.h>
#endif

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "eclipse.h"
#include "gucci.h"
#include "soundgarden.h"
#include "redshirt.h"

#include "app/app.h"
#include "app/globals.h"
#include "app/miscutils.h"
#include "app/opengl_interface.h"

#include "options/options.h"

#include "game/game.h"

#include "world/world.h"
#include "world/player.h"
#include "world/computer/databank.h"

#include "interface/interface.h"
#include "interface/taskmanager/taskmanager.h"
#include "interface/localinterface/cmdpalette.h"

#include "mmgr.h"


#define PALETTE_MAXROWS     8
#define PALETTE_MAXITEMS    64
#define PALETTE_WIDTH       360
#define PALETTE_ROWHEIGHT   18
#define PALETTE_INPUTHEIGHT 22

struct PaletteItem
{
    char title [SIZE_DATA_TITLE];
    float version;
    int size;
};

static char query [64] = "";
static PaletteItem items [PALETTE_MAXITEMS];
static int numItems = 0;
static int selected = 0;
static int firstRow = 0;


// Case-insensitive substring match, treating '_' in titles as a space
static bool Matches ( const char *title, const char *q )
{
    if ( !q[0] ) return true;

    size_t tlen = strlen ( title );
    size_t qlen = strlen ( q );

    for ( size_t start = 0; start + qlen <= tlen; ++start ) {
        size_t i = 0;
        for ( ; i < qlen; ++i ) {
            char a = (char) tolower ( (unsigned char) title[start + i] );
            char b = (char) tolower ( (unsigned char) q[i] );
            if ( a == '_' ) a = ' ';
            if ( b == '_' ) b = ' ';
            if ( a != b ) break;
        }
        if ( i == qlen ) return true;
    }
    return false;
}

static void DisplayName ( const char *title, char *result, size_t resultSize )
{
    UplinkStrncpy ( result, title, resultSize );
    for ( char *c = result; *c; ++c )
        if ( *c == '_' ) *c = ' ';
}

static Gfx2dColor ThemeColour ( char *name )
{
    ColourOption *col = app->GetOptions ()->GetColour ( name );
    Gfx2dColor result = { col->r, col->g, col->b, 1.0f };
    return result;
}

static void SetColour ( char *name )
{
    ColourOption *col = app->GetOptions ()->GetColour ( name );
    Gfx2d_SetColor ( col->r, col->g, col->b, 1.0f );
}

static void GetPanelPos ( int &x, int &y )
{
    int screenw = app->GetOptions ()->GetOptionValue ( "graphics_screenwidth" );
    int screenh = app->GetOptions ()->GetOptionValue ( "graphics_screenheight" );
    x = ( screenw - PALETTE_WIDTH ) / 2;
    y = screenh / 4;
}

bool CommandPalette::IsOpen ()
{
    return EclGetButton ( "cmdpalette_bg" ) != NULL;
}

void CommandPalette::Toggle ()
{
    if ( IsOpen () ) Close ();
    else             Open ();
}

void CommandPalette::Open ()
{
    if ( IsOpen () ) return;
    if ( !game || !game->IsRunning () ) return;

    query[0] = '\0';
    selected = 0;
    firstRow = 0;

    int x, y;
    GetPanelPos ( x, y );
    int height = PALETTE_INPUTHEIGHT + PALETTE_MAXROWS * PALETTE_ROWHEIGHT + 24;

    EclRegisterButton ( x, y, PALETTE_WIDTH, height, "", "", "cmdpalette_bg" );
    EclRegisterButtonCallbacks ( "cmdpalette_bg", BackgroundDraw, NULL, NULL, NULL );

    EclRegisterButton ( x + 1, y + 1, PALETTE_WIDTH - 2, PALETTE_INPUTHEIGHT, "", "Type part of a program's name", "cmdpalette_input" );
    EclRegisterButtonCallbacks ( "cmdpalette_input", InputDraw, NULL, NULL, NULL );

    for ( int i = 0; i < PALETTE_MAXROWS; ++i ) {
        char name [32];
        UplinkSnprintf ( name, sizeof ( name ), "cmdpalette_item %d", i );
        EclRegisterButton ( x + 4, y + PALETTE_INPUTHEIGHT + 4 + i * PALETTE_ROWHEIGHT, PALETTE_WIDTH - 8, PALETTE_ROWHEIGHT - 2, "", "Run this program", name );
        EclRegisterButtonCallbacks ( name, ItemDraw, ItemClick, button_click, ItemHighlight );
    }

    EclRegisterButton ( x + 1, y + height - 18, PALETTE_WIDTH - 2, 16, "", "", "cmdpalette_hint" );
    EclRegisterButtonCallbacks ( "cmdpalette_hint", HintDraw, NULL, NULL, NULL );

    Refresh ();

    SgPlaySound ( RsArchiveFileOpen ( "sounds/softwaremenu.wav" ), "sounds/softwaremenu.wav", false );
}

void CommandPalette::Close ()
{
    if ( !IsOpen () ) return;

    EclRemoveButton ( "cmdpalette_bg" );
    EclRemoveButton ( "cmdpalette_input" );
    EclRemoveButton ( "cmdpalette_hint" );
    for ( int i = 0; i < PALETTE_MAXROWS; ++i ) {
        char name [32];
        UplinkSnprintf ( name, sizeof ( name ), "cmdpalette_item %d", i );
        EclRemoveButton ( name );
    }
}

void CommandPalette::Refresh ()
{
    // Collect matching programs, one entry per title and version

    numItems = 0;
    DataBank *db = &(game->GetWorld ()->GetPlayer ()->gateway.databank);

    for ( int i = 0; i < db->GetDataSize (); ++i ) {
        Data *data = db->GetDataFile (i);
        if ( !data || data->TYPE != DATATYPE_PROGRAM ) continue;
        if ( !Matches ( data->title, query ) ) continue;

        bool duplicate = false;
        for ( int j = 0; j < numItems; ++j )
            if ( strcmp ( items[j].title, data->title ) == 0 && items[j].version == data->version )
                duplicate = true;
        if ( duplicate || numItems >= PALETTE_MAXITEMS ) continue;

        UplinkStrncpy ( items[numItems].title, data->title, sizeof ( items[numItems].title ) );
        items[numItems].version = data->version;
        items[numItems].size = data->size;
        ++numItems;
    }

    // Sort by name, newest version first (small list, insertion sort)

    for ( int i = 1; i < numItems; ++i ) {
        PaletteItem item = items[i];
        int j = i - 1;
        while ( j >= 0 ) {
            int cmp = strcmp ( items[j].title, item.title );
            if ( cmp < 0 || ( cmp == 0 && items[j].version >= item.version ) ) break;
            items[j + 1] = items[j];
            --j;
        }
        items[j + 1] = item;
    }

    if ( selected >= numItems ) selected = numItems - 1;
    if ( selected < 0 ) selected = 0;
    if ( selected < firstRow ) firstRow = selected;
    if ( selected >= firstRow + PALETTE_MAXROWS ) firstRow = selected - PALETTE_MAXROWS + 1;
    if ( firstRow < 0 ) firstRow = 0;

    EclDirtyButton ( "cmdpalette_bg" );
}

void CommandPalette::RunSelected ()
{
    if ( selected < 0 || selected >= numItems ) return;

    char title [SIZE_DATA_TITLE];
    UplinkStrncpy ( title, items[selected].title, sizeof ( title ) );
    float version = items[selected].version;

    Close ();

    game->GetInterface ()->GetTaskManager ()->RunSoftware ( title, version );
    SgPlaySound ( RsArchiveFileOpen ( "sounds/runsoftware.wav" ), "sounds/runsoftware.wav", false );
}

bool CommandPalette::KeyPressed ( unsigned char key )
{
    if ( !IsOpen () ) return false;

    size_t len = strlen ( query );

    if ( key == 27 ) {                                  // Esc
        Close ();
    }
    else if ( key == 13 || key == '\r' ) {              // Enter
        RunSelected ();
    }
    else if ( key == 8 || key == 127 ) {                // Backspace
        if ( len > 0 ) query[len - 1] = '\0';
        selected = 0;
        Refresh ();
    }
    else if ( key == '\t' ) {                           // Tab: next item
        if ( numItems > 0 ) selected = ( selected + 1 ) % numItems;
        Refresh ();
    }
    else if ( key >= 32 && key < 127 ) {
        if ( len + 1 < sizeof ( query ) ) {
            query[len] = (char) key;
            query[len + 1] = '\0';
        }
        selected = 0;
        Refresh ();
    }

    return true;
}

bool CommandPalette::SpecialKeyPressed ( int key )
{
    if ( !IsOpen () ) return false;

    if ( key == GCI_KEY_UP ) {
        if ( selected > 0 ) --selected;
        Refresh ();
        return true;
    }
    if ( key == GCI_KEY_DOWN ) {
        if ( selected < numItems - 1 ) ++selected;
        Refresh ();
        return true;
    }
    return false;
}

void CommandPalette::BackgroundDraw ( Button *button, bool highlighted, bool clicked )
{
    Gfx2dColor a = ThemeColour ( "PanelBackgroundA" );
    Gfx2dColor b = ThemeColour ( "PanelBackgroundB" );
    Gfx2d_FillGradientRect ( button->x, button->y, button->width, button->height, a, a, b, b );
    SetColour ( "PanelBorder" );
    Gfx2d_DrawRect ( button->x, button->y, button->width, button->height );

    // Redraw the children on top, since Eclipse only redraws dirty buttons
    EclDirtyButton ( "cmdpalette_input" );
    EclDirtyButton ( "cmdpalette_hint" );
    for ( int i = 0; i < PALETTE_MAXROWS; ++i ) {
        char name [32];
        UplinkSnprintf ( name, sizeof ( name ), "cmdpalette_item %d", i );
        EclDirtyButton ( name );
    }
}

void CommandPalette::InputDraw ( Button *button, bool highlighted, bool clicked )
{
    Gfx2dColor a = ThemeColour ( "DarkPanelA" );
    Gfx2dColor b = ThemeColour ( "DarkPanelB" );
    Gfx2d_FillGradientRect ( button->x, button->y, button->width, button->height, a, a, b, b );

    char line [128];
    char *handle = game->GetWorld ()->GetPlayer ()->handle;
    UplinkSnprintf ( line, sizeof ( line ), "%s@gateway:~$ run ", handle );
    SetColour ( "DimmedText" );
    GciDrawText ( button->x + 6, button->y + 15, line );

    int promptw = GciTextWidth ( line );
    SetColour ( "DefaultText" );
    GciDrawText ( button->x + 6 + promptw, button->y + 15, query );

    // Blinking cursor
    if ( ( (long) ( EclGetAccurateTime () / 500.0 ) ) % 2 == 0 ) {
        int cx = button->x + 6 + promptw + GciTextWidth ( query ) + 1;
        SetColour ( "TitleText" );
        Gfx2d_FillRect ( cx, button->y + 5, 6, 12 );
    }
    EclDirtyButton ( button->name );                   // keep the cursor blinking
}

void CommandPalette::ItemDraw ( Button *button, bool highlighted, bool clicked )
{
    int row;
    sscanf ( button->name, "cmdpalette_item %d", &row );
    int index = firstRow + row;
    if ( index >= numItems ) {
        if ( row == 0 ) {
            SetColour ( "DimmedText" );
            GciDrawText ( button->x + 6, button->y + 12, numItems == 0 && query[0] ? (char *) "no matching programs in memory" : (char *) "no programs in memory" );
        }
        return;
    }

    if ( index == selected ) {
        Gfx2dColor a = ThemeColour ( "ButtonHighlightedA" );
        Gfx2dColor b = ThemeColour ( "ButtonHighlightedB" );
        Gfx2d_FillGradientRect ( button->x, button->y, button->width, button->height, a, a, b, b );
        SetColour ( "PanelHighlightBorder" );
        Gfx2d_DrawRect ( button->x, button->y, button->width, button->height );
    }

    char name [SIZE_DATA_TITLE];
    DisplayName ( items[index].title, name, sizeof ( name ) );
    SetColour ( index == selected ? "TitleText" : "DefaultText" );
    GciDrawText ( button->x + 6, button->y + 12, name );

    char details [32];
    UplinkSnprintf ( details, sizeof ( details ), "v%.1f   %d GQ", items[index].version, items[index].size );
    SetColour ( "DimmedText" );
    GciDrawText ( button->x + button->width - GciTextWidth ( details ) - 6, button->y + 12, details );
}

void CommandPalette::ItemHighlight ( Button *button )
{
    int row;
    sscanf ( button->name, "cmdpalette_item %d", &row );
    if ( firstRow + row < numItems && firstRow + row != selected ) {
        selected = firstRow + row;
        EclDirtyButton ( "cmdpalette_bg" );
    }
    button_highlight ( button );
}

void CommandPalette::ItemClick ( Button *button )
{
    int row;
    sscanf ( button->name, "cmdpalette_item %d", &row );
    if ( firstRow + row < numItems ) {
        selected = firstRow + row;
        RunSelected ();
    }
}

void CommandPalette::HintDraw ( Button *button, bool highlighted, bool clicked )
{
    char hint [96];
    UplinkSnprintf ( hint, sizeof ( hint ), "enter run   up/down pick   esc close   (%d program%s)",
                     numItems, numItems == 1 ? "" : "s" );
    SetColour ( "DimmedText" );
    GciDrawText ( button->x + 6, button->y + 11, hint );
}
