#ifndef _included_cmdpalette_h
#define _included_cmdpalette_h

// CommandPalette.h
// A keyboard launcher for software, opened with F2 in game.
//
// Type part of a program's name, pick with the arrow keys or the mouse, and
// press Enter to run it. It lists the programs in the player's gateway memory
// and runs them through the TaskManager, the same as the software menu.
// Colours come from the theme (panel, button and text colours).

class Button;

class CommandPalette
{

public:

    static void Toggle ();
    static void Open ();
    static void Close ();
    static bool IsOpen ();

    // Return true if the key was used by the palette
    static bool KeyPressed ( unsigned char key );
    static bool SpecialKeyPressed ( int key );

protected:

    static void Refresh ();
    static void RunSelected ();

    static void BackgroundDraw ( Button *button, bool highlighted, bool clicked );
    static void InputDraw ( Button *button, bool highlighted, bool clicked );
    static void ItemDraw ( Button *button, bool highlighted, bool clicked );
    static void ItemClick ( Button *button );
    static void ItemHighlight ( Button *button );
    static void HintDraw ( Button *button, bool highlighted, bool clicked );

};

#endif // _included_cmdpalette_h
