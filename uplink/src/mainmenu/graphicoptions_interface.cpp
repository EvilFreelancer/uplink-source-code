
#ifdef WIN32
#include <windows.h>
#endif

#include <GL/gl.h>

#include <GL/glu.h>

#include "soundgarden.h"
#include "redshirt.h"
#include "gucci.h"
#include "ui_scale.h"

#include "app/app.h"
#include "app/globals.h"
#include "app/miscutils.h"
#include "app/opengl.h"
#include "app/opengl_interface.h"
#include "app/serialise.h"

#include "options/options.h"

#include "mainmenu/mainmenu.h"
#include "mainmenu/graphicoptions_interface.h"
#include "mainmenu/login_interface.h"

#include "mmgr.h"


int GraphicOptionsInterface::newScreenWidth = 0;
int GraphicOptionsInterface::newScreenHeight = 0;
int GraphicOptionsInterface::newColourDepth = 0;
int GraphicOptionsInterface::newRefresh = 0;
bool GraphicOptionsInterface::screenSettingsChanged = false;

static const int modesPerPage = 15;
static int newUiScale = 0;

void GraphicOptionsInterface::ShowResolutions(int page)
{
    bool fullscreen = false;
    for (int i = 0; ; ++i) {
        char name[48];
        UplinkSnprintf(name, sizeof(name), "graphic_option %d", i);
        Button *option = EclGetButton(name);
        if (!option) break;
        UplinkSnprintf(name, sizeof(name), "graphic_value %d", i);
        bool enabled = EclGetButton(name)->caption[0] == '1';
        if (!strcmp(option->caption, "fullscreen")) fullscreen = enabled;
    }
    GciScreenModeList *modes = GciListScreenModes(fullscreen);
    int count = modes->NumUsed();
    if (page == 0 && count > 0) {
        int selected = 0;
        for (; selected < count; ++selected) {
            GciScreenMode *mode = modes->GetData(selected);
            if (newScreenWidth == (int)mode->w && newScreenHeight == (int)mode->h) break;
        }
        if (selected == count) {
            // A window-only preset may not exist after switching to fullscreen.
            newScreenWidth = modes->GetData(0)->w;
            newScreenHeight = modes->GetData(0)->h;
            screenSettingsChanged = true;
        }
    }
    int pages = (count + modesPerPage - 1) / modesPerPage;
    if (page >= pages) page = 0;
    Button *next = EclGetButton("graphic_nextpage");
    next->userinfo = page;
    char caption[48];
    UplinkSnprintf(caption, sizeof(caption), "More (%d/%d)", page + 1, pages);
    next->SetCaption(caption);
    next->x = pages > 1 ? 50 : -200;
    for (int i = 0; i < modesPerPage; ++i) {
        char name[48];
        UplinkSnprintf(name, sizeof(name), "graphic 1 %d 0", i);
        Button *row = EclGetButton(name);
        int index = page * modesPerPage + i;
        row->x = index < count ? 50 : -200;
        if (index < count) {
            GciScreenMode *mode = modes->GetData(index);
            UplinkSnprintf(caption, sizeof(caption), "%ux%u", mode->w, mode->h);
            row->SetCaption(caption);
        }
    }
    GciDeleteScreenModeArrayData(modes);
    delete modes;
}

void GraphicOptionsInterface::ResolutionPageClick ( Button *button )
{
    ShowResolutions(button->userinfo + 1);
}


void GraphicOptionsInterface::ReturnToMainMenuClick ( Button *button )
{

	app->GetMainMenu ()->RunScreen ( MAINMENU_OPTIONS );

}

void GraphicOptionsInterface::ApplyClick ( Button *button )
{

	GraphicOptionsInterface *thisint = (GraphicOptionsInterface *) app->GetMainMenu ()->GetMenuScreen ();
	UplinkAssert (thisint);

	int index = 0;
	char name1 [64];
	UplinkSnprintf ( name1, sizeof ( name1 ), "graphic_option %d", index );

    bool shutdownRequired = false;

	while ( EclGetButton ( name1 ) != NULL ) {

		// Look up the next option button

		char name2 [64];
		UplinkSnprintf ( name2, sizeof ( name2 ), "graphic_value %d", index );

		Button *namebutton = EclGetButton ( name1 );
		Button *valuebutton = EclGetButton ( name2 );

		UplinkAssert (namebutton);
		UplinkAssert (valuebutton);

		// Extract the values

		char optionname [64];
		int newvalue;
		UplinkSnprintf ( optionname, sizeof ( optionname ), "%s_%s", thisint->optionTYPE, namebutton->caption );
		sscanf ( valuebutton->caption, "%d", &newvalue );
		
		// If they've changed, update them

		Option *thisoption = app->GetOptions ()->GetOption (optionname);

        if ( thisoption && thisoption->value != newvalue ) {
			bool thisShutdown = thisint->ChangeOptionValue ( optionname, newvalue );
            if ( thisShutdown )
                shutdownRequired = true;
        }

		// Next button

		++index;
		UplinkSnprintf ( name1, sizeof ( name1 ), "graphic_option %d", index );

	}

    if ( screenSettingsChanged ) {

        app->GetOptions ()->RequestShutdownChange ( "graphics_screenwidth", newScreenWidth );
        app->GetOptions ()->RequestShutdownChange ( "graphics_screenheight", newScreenHeight );
        app->GetOptions ()->RequestShutdownChange ( "graphics_screendepth", newColourDepth );
        app->GetOptions ()->RequestShutdownChange ( "graphics_screenrefresh", newRefresh );
        app->GetOptions()->RequestShutdownChange("graphics_uiscale", newUiScale);
        shutdownRequired = true;

    }

    if ( shutdownRequired ) {
    
        create_msgbox ( "Shutdown", "Uplink must be restarted\nbefore this change can occur" );		
        EclRegisterButtonCallback ( "msgbox_close", ExitGameClick );
        EclRegisterButtonCallback ( "msgbox_title", ExitGameClick );

    }

}

void GraphicOptionsInterface::ToggleBoxDraw ( Button *button, bool highlighted, bool clicked )
{

	UplinkAssert (button);

	if ( button->caption [0] == '0' )
		imagebutton_draw ( button, false, false );

	else
		imagebutton_draw ( button, true, true );

}

void GraphicOptionsInterface::ToggleBoxClick ( Button *button )
{

	UplinkAssert (button);

	// Get the button index

	char unused [64];
	int buttonindex;
	sscanf ( button->name, "%s %d", unused, &buttonindex );

	// Grab the appropriate button

	char name2 [64];
	UplinkSnprintf ( name2, sizeof ( name2 ), "graphic_value %d", buttonindex );
	Button *button2 = EclGetButton ( name2 );
	UplinkAssert (button2);

	// Read the value from the button
	
	if ( button2->caption [0] == '0' ) 
		button2->SetCaption ( "1" );

	else
		button2->SetCaption ( "0" );

    UplinkSnprintf(name2, sizeof(name2), "graphic_option %d", buttonindex);
    if (!strcmp(EclGetButton(name2)->caption, "fullscreen")) ShowResolutions(0);

}


GraphicOptionsInterface::GraphicOptionsInterface ()
{
}

GraphicOptionsInterface::~GraphicOptionsInterface ()
{
}

bool GraphicOptionsInterface::ChangeOptionValue ( char *option, int newvalue )
{

	//
	// Deal with specific options
	//

	if ( strcmp ( option, "graphics_buttonanimations" ) == 0 ) {

    	app->GetOptions ()->SetOptionValue ( option, newvalue );

		if ( newvalue == 0 ) EclDisableAnimations ();
		else				 EclEnableAnimations ();

        return false;

	}
	else if ( strcmp ( option, "graphics_fasterbuttonanimations" ) == 0 ) {

    	app->GetOptions ()->SetOptionValue ( option, newvalue );

		if ( newvalue == 0 ) EclDisableFasterAnimations ();
		else                 EclEnableFasterAnimations ();

        return false;

	}
	else if ( strcmp ( option, "graphics_fullscreen" ) == 0 ||
         strcmp ( option, "graphics_screendepth" ) == 0 ||
         strcmp ( option, "graphics_screenrefresh" ) == 0 ||
         strcmp ( option, "graphics_safemode" ) == 0 || 
         strcmp ( option, "graphics_screenwidth" ) == 0 ||
         strcmp ( option, "graphics_screenheight" ) == 0 ) {

        app->GetOptions ()->RequestShutdownChange ( option, newvalue );

        return true;

	}
#ifdef WIN32
	else if ( strcmp ( option, "graphics_softwarerendering" ) == 0 ) {

		if ( !opengl_setSoftwareRendering ( newvalue != 0 ) ) {
			if ( newvalue == 0 ) {
				create_msgbox ( "Error", "Uplink cannot turn off software rendering.\nUplink directory must be writable.\n" );
			}
			else {
				create_msgbox ( "Error", "Uplink cannot turn on software rendering.\n"
										 "Uplink directory must be writable\n"
										 "also opengl32.dll.bak is needed\n"
										 "in Uplink directory." );
			}
			app->GetOptions ()->SetOptionValue ( "graphics_softwarerendering", opengl_isSoftwareRendering () );
			return false;
		}
		else {
			app->GetOptions ()->SetOptionValue ( "graphics_softwarerendering", opengl_isSoftwareRendering () );
			return true;
		}

	}
#endif
    else {

        app->GetOptions ()->SetOptionValue ( option, newvalue );
        return false;

    }

}

void GraphicOptionsInterface::ScreenOptionDraw ( Button *button, bool highlighted, bool clicked )
{

    UplinkAssert (button);
   
    char unused [128];
    int type;
    int valueA;
    int valueB;
    sscanf ( button->name, "%s %d %d %d", unused, &type, &valueA, &valueB );
    if (type == 1 && sscanf(button->caption, "%dx%d", &valueA, &valueB) != 2) return;

    bool currentValue = false;
    if ( type == 1 && 
         valueA == newScreenWidth && 
         valueB == newScreenHeight ) {
        currentValue = true;
    }
    else if ( type == 2 && valueA == newColourDepth ) {
        currentValue = true;

    }
    else if ( type == 3 && valueA == newRefresh ) {
        currentValue = true;

    }


    else if (type == 4 && valueA == newUiScale) {
        currentValue = true;
    }

    if ( highlighted || clicked || currentValue ) {

	    glBegin ( GL_QUADS );		
		    SetColour ( "PanelHighlightA" );	glVertex2i ( button->x, button->y + button->height );
		    SetColour ( "PanelHighlightB" );	glVertex2i ( button->x, button->y );
		    SetColour ( "PanelHighlightA" );	glVertex2i ( button->x + button->width, button->y );
		    SetColour ( "PanelHighlightB" );	glVertex2i ( button->x + button->width, button->y + button->height );
	    glEnd ();

    }
    else {

	    glBegin ( GL_QUADS );		
		    SetColour ( "PanelBackgroundA" );   glVertex2i ( button->x, button->y + button->height );
		    SetColour ( "PanelBackgroundB" );   glVertex2i ( button->x, button->y );
		    SetColour ( "PanelBackgroundA" );   glVertex2i ( button->x + button->width, button->y );
		    SetColour ( "PanelBackgroundB" );   glVertex2i ( button->x + button->width, button->y + button->height );
	    glEnd ();

    }

    if ( clicked || currentValue ) {

        SetColour ( "PanelHighlightBorder" );
        border_draw ( button );

    }
    else {

	    SetColour ( "PanelBorder" );
	    border_draw ( button );

    }

	int xpos = (button->x + button->width  / 2) - ( GciTextWidth ( button->caption ) / 2 );
	int ypos = (button->y + button->height / 2) + 2;

    SetColour ( "DefaultText" );
    GciDrawText ( xpos, ypos, button->caption );

}

void GraphicOptionsInterface::ScreenOptionClick ( Button *button )
{

    // 
    // Change new button

    UplinkAssert (button);

    char unused [128];
    int type;
    int valueA;
    int valueB;
    sscanf ( button->name, "%s %d %d %d", unused, &type, &valueA, &valueB );
    if (type == 1 && sscanf(button->caption, "%dx%d", &valueA, &valueB) != 2) return;

    if ( type == 1 ) {

        newScreenWidth = valueA;
        newScreenHeight = valueB;

    }
    else if ( type == 2 ) {
        
        newColourDepth = valueA;

    }
    else if ( type == 3 ) {

        newRefresh = valueA;

    }
    else if (type == 4) {
        newUiScale = valueA;
    }

    screenSettingsChanged = true;

    int screenW = app->GetOptions ()->GetOptionValue ( "graphics_screenwidth" );
    int screenH = app->GetOptions ()->GetOptionValue ( "graphics_screenheight" );
    int startY = screenH - 170;
    EclDirtyRectangle ( 0, startY, screenW, screenH - startY );

}

void GraphicOptionsInterface::ExitGameClick ( Button *button )
{

	app->Close ();

}

void GraphicOptionsInterface::SetOptionTYPE ( char *newtype )
{

	UplinkStrncpy ( optionTYPE, newtype, sizeof ( optionTYPE ) );

	//
	// Build a list of all options of this type
	//

	LList <Option *> *options = app->GetOptions ()->GetAllOptions ( newtype, false );
	
	//
	// Create Title
	//

	int screenw = app->GetOptions ()->GetOptionValue ("graphics_screenwidth");
	int screenh = app->GetOptions ()->GetOptionValue ("graphics_screenheight");

	char title [64];
	UplinkSnprintf ( title, sizeof ( title ), "%s options", optionTYPE );
	RegisterButton ( screenw - 210, screenh - 40, 200, 15, title, "Close this options screen", "graphic_title" );
	EclRegisterButtonCallback ( "graphic_title", ReturnToMainMenuClick );
	EclRegisterMovement ( "graphic_title", screenw - 210, screenh - 100 - options->Size () * 20, 500 );

	//
	// Create Each option name and text edit box
	//

	for ( int i = 0; i < options->Size (); ++i ) {
	
		Option *option = options->GetData (i);
		UplinkAssert (option);

		char name1 [64];
		char name2 [64];

		UplinkSnprintf ( name1, sizeof ( name1 ), "graphic_option %d", i );
		UplinkSnprintf ( name2, sizeof ( name2 ), "graphic_value %d", i );

		char *optionname = strchr ( option->name, '_' ) + 1;
		
		char value [8];
		UplinkSnprintf ( value, sizeof ( value ), "%d", option->value );

		RegisterButton ( screenw - 210, screenh - 40, 150, 15, optionname, option->tooltip, name1 );
		EclRegisterButtonCallbacks ( name1, button_draw, ToggleBoxClick, button_click, button_highlight );
        
		if ( option->yesorno ) {

			RegisterButton ( screenw - 60, screenh - 40, 15, 15, value, "click to Enable or Disable this option", name2 );
			button_assignbitmaps ( name2, "mainmenu/optionno.tif", "mainmenu/optionyes.tif", "mainmenu/optionyes.tif" );
			EclRegisterButtonCallbacks ( name2, ToggleBoxDraw, ToggleBoxClick, button_click, button_highlight );

		}
		else {

			RegisterButton ( screenw - 60, screenh - 40, 50, 15, value, "enter the new value here", name2 );
			EclRegisterButtonCallbacks ( name2, textbutton_draw, NULL, button_click, button_highlight );
            EclMakeButtonEditable ( name2 );

		}

		int timems = (int) ( 500 * ((float) (i + 1) / (float) options->Size ()) );
		EclRegisterMovement ( name1, screenw - 210, screenh - 90 - i * 20, timems );
		EclRegisterMovement ( name2, screenw - 60, screenh - 90 - i * 20, timems );

	}

	delete options;

	// 
	// Create "Apply" button
	//

	RegisterButton ( screenw - 210, screenh - 40, 145, 15, "Apply Changes", "Apply all changes", "graphic_apply" );
	EclRegisterButtonCallback ( "graphic_apply", ApplyClick );

}

void GraphicOptionsInterface::Create ()
{
	
	if ( !IsVisible () ) {

		MainMenuScreen::Create ();

		int screenw = app->GetOptions ()->GetOptionValue ("graphics_screenwidth");
		int screenh = app->GetOptions ()->GetOptionValue ("graphics_screenheight");

		//
		// Close button

		RegisterButton ( screenw - 60, screenh - 40, 50, 15, "Close", "Return to Options menu", "graphic_return" );
		EclRegisterButtonCallback ( "graphic_return", ReturnToMainMenuClick );
		
		//
		// Set me up baby

		SetOptionTYPE ( "graphics" );

        //
        // Additional resolution change buttons

        int startY = screenh - modesPerPage * 20 - 70;
        RegisterButton(50, startY, 100, 15, "RESOLUTION", "Select your screen resolution", "graphic_screenrestitle");
        for (int i = 0; i < modesPerPage; ++i) {
            char name[48];
            UplinkSnprintf(name, sizeof(name), "graphic 1 %d 0", i);
            RegisterButton(50, startY + 30 + i * 20, 100, 15, "", "Choose this resolution", name);
            EclRegisterButtonCallbacks(name, ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight);
        }
        RegisterButton(50, startY + 30 + modesPerPage * 20, 100, 15, "", "Next page of resolutions", "graphic_nextpage");
        EclRegisterButtonCallback("graphic_nextpage", ResolutionPageClick);

        RegisterButton ( 170, startY, 100, 15, "COLOUR DEPTH", "Select your colour depth", "graphic_colourdepthtitle" );
        RegisterButton ( 170, startY + 30, 100, 15, "8 Bit", "Choose this colour depth", "graphic 2 8 0" );
        RegisterButton ( 170, startY + 50, 100, 15, "16 Bit", "Choose this colour depth", "graphic 2 16 0" );
        RegisterButton ( 170, startY + 70, 100, 15, "32 Bit", "Choose this colour depth", "graphic 2 32 0" );
        EclRegisterButtonCallbacks ( "graphic 2 8 0", ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight );
        EclRegisterButtonCallbacks ( "graphic 2 16 0", ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight );
        EclRegisterButtonCallbacks ( "graphic 2 32 0", ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight );

        RegisterButton ( 290, startY, 100, 15, "REFRESH", "Select your refresh rate", "graphic_refreshtitle" );
        RegisterButton ( 290, startY + 30, 100, 15, "60 Hz", "Choose this refresh rate", "graphic 3 60 0" );
        RegisterButton ( 290, startY + 50, 100, 15, "70 Hz", "Choose this refresh rate", "graphic 3 70 0" );
        RegisterButton ( 290, startY + 70, 100, 15, "75 Hz", "Choose this refresh rate", "graphic 3 75 0" );
        RegisterButton ( 290, startY + 90, 100, 15, "85 Hz", "Choose this refresh rate", "graphic 3 85 0" );
        RegisterButton ( 290, startY + 110, 100, 15, "100 Hz", "Choose this refresh rate", "graphic 3 100 0" );
        EclRegisterButtonCallbacks ( "graphic 3 60 0", ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight );
        EclRegisterButtonCallbacks ( "graphic 3 70 0", ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight );
        EclRegisterButtonCallbacks ( "graphic 3 75 0", ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight );
        EclRegisterButtonCallbacks ( "graphic 3 85 0", ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight );
        EclRegisterButtonCallbacks ( "graphic 3 100 0", ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight );


        RegisterButton(170, startY + 110, 100, 15, "UI SCALE", "Interface size after restart", "graphic_scale_title");
        int scaleY = startY + 140;
        for (int percent : GciScaleOptions) {
            char name[48], caption[16] = "Auto";
            UplinkSnprintf(name, sizeof(name), "graphic 4 %d 0", percent);
            if (percent) {
                UplinkSnprintf(caption, sizeof(caption), "%d%%", percent);
            }
            RegisterButton(170, scaleY, 100, 15, caption, "Scale the interface after restart", name);
            EclRegisterButtonCallbacks(name, ScreenOptionDraw, ScreenOptionClick, button_click, button_highlight);
            scaleY += 20;
        }
        newUiScale = app->GetOptions()->GetOptionValue("graphics_uiscale");
        GciWindowSize(&newScreenWidth, &newScreenHeight);
        newColourDepth = app->GetOptions ()->GetOptionValue ("graphics_screendepth");
        newRefresh = app->GetOptions ()->GetOptionValue ("graphics_screenrefresh" );
        screenSettingsChanged = false;
        ShowResolutions(0);

	}

}

/*
void GraphicOptionsInterface::Remove ()
{

	if ( IsVisible () )
		MainMenuScreen::Remove();

}
*/

void GraphicOptionsInterface::Update ()
{
}

bool GraphicOptionsInterface::IsVisible ()
{

	return ( EclGetButton ( "graphic_return" ) != NULL );

}


int  GraphicOptionsInterface::ScreenID ()
{

	return MAINMENU_GRAPHICOPTIONS;

}

