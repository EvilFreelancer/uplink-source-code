// MainMenuScreen.cpp: implementation of the MainMenuScreen class.
//
//////////////////////////////////////////////////////////////////////

#include "eclipse.h"
#include "gucci.h"

#include "app/app.h"
#include "app/localization.h"
#include "app/miscutils.h"
#include "app/opengl_interface.h"
#include "app/serialise.h"
#include "eclipse.h"

#include "options/options.h"

#include "mainmenu/mainmenuscreen.h"

#include "mmgr.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

MainMenuScreen::MainMenuScreen()
{
	this->interface_buttons = new DArray<char *>;
}

MainMenuScreen::~MainMenuScreen()
{
	DeleteDArrayData( this->interface_buttons );
	delete this->interface_buttons;
	this->interface_buttons = NULL;
}

void MainMenuScreen::LanguageDraw ( Button *button, bool highlighted, bool clicked )
{
    button_draw(button, highlighted, clicked);
    const char *label = Localization::IsRussian() ? "English" : "Русский";
    GciDrawLiteral(button->x + (button->width - GciLiteralWidth(label, HELVETICA_12)) / 2,
                   button->y + button->height / 2 + 4, label, HELVETICA_12);
}

void MainMenuScreen::LanguageClick ( Button *button )
{
    bool russian = !Localization::IsRussian ();
    app->GetOptions ()->SetOptionValue ( "game_russian", russian ? 1 : 0 );
    Localization::SetRussian ( russian );
    EclDirtyRectangle ( 0, 0, app->GetOptions ()->GetOptionValue ( "graphics_screenwidth" ),
                        app->GetOptions ()->GetOptionValue ( "graphics_screenheight" ) );
}

void MainMenuScreen::RegisterLanguageButton ( int x, int y )
{
    if (!Localization::RussianAvailable()) return;
    RegisterButton ( x, y, 100, 26, "", "Change language", "language_switch" );
    EclRegisterButtonCallbacks ( "language_switch", LanguageDraw, LanguageClick, button_click, button_highlight );
}

void MainMenuScreen::LanguageOptionDraw ( Button *button, bool highlighted, bool clicked )
{
    const bool selected = button->userinfo == Localization::IsRussian();
    button_draw(button, highlighted && !selected, clicked && !selected);
    if (selected) {
        SetColour("TextBorder");
        border_draw(button);
    }
}

void MainMenuScreen::LanguageOptionClick ( Button *button )
{
    if (button->userinfo != Localization::IsRussian()) LanguageClick(button);
}

void MainMenuScreen::RegisterLanguageOptions ( int x, int y )
{
    if (!Localization::RussianAvailable()) return;
    RegisterButton(x, y, 60, 24, "Language", "language_label");
    EclRegisterButtonCallbacks("language_label", button_draw, NULL, NULL, NULL);
    RegisterButton(x + 64, y, 66, 24, "Русский", "Change language", "language_ru");
    RegisterButton(x + 134, y, 66, 24, "English", "Change language", "language_en");
    EclGetButton("language_ru")->userinfo = 1;
    EclGetButton("language_en")->userinfo = 0;
    EclRegisterButtonCallbacks("language_ru", LanguageOptionDraw, LanguageOptionClick, button_click, button_highlight);
    EclRegisterButtonCallbacks("language_en", LanguageOptionDraw, LanguageOptionClick, button_click, button_highlight);
}

void MainMenuScreen::Create ()
{	
	
	// Background picture

	int screenw = app->GetOptions ()->GetOptionValue ("graphics_screenwidth");
	int screenh = app->GetOptions ()->GetOptionValue ("graphics_screenheight");

	RegisterButton ( SX(320) - 170, 75, 425, 60, "", "mainmenu_background" );
	button_assignbitmap ( "mainmenu_background", "mainmenu/uplinklogo.tif" );		
	EclRegisterButtonCallbacks ( "mainmenu_background", imagebutton_draw, NULL, NULL, NULL );

	//RegisterButton ( SX(320) - 165, 75 + 60, 330, 15, "", "mainmenu_version" );
	//button_assignbitmap ( "mainmenu_version", "mainmenu/versionnew.tif" );
	//EclRegisterButtonCallbacks ( "mainmenu_version", imagebutton_draw, NULL, NULL, NULL );

}

void MainMenuScreen::Remove ()
{
	DArray<char *> *btns = this->interface_buttons;
	for ( int i = 0; i < btns->Size(); ++i ) {
		if ( btns->ValidIndex( i ) ) {
			char *btn_name = btns->GetData( i );
			if ( (NULL != btn_name) && ('\0' != btn_name[0]) )
				EclRemoveButton( btn_name );
		}
	}
	//EclRemoveButton ( "mainmenu_background" );
	//EclRemoveButton ( "mainmenu_version" );

}

bool MainMenuScreen::ReturnKeyPressed ()
{

	return false;

}

void MainMenuScreen::Update ()
{
}

bool MainMenuScreen::IsVisible ()
{
	return false;
}

int MainMenuScreen::ScreenID ()
{

	return 0;

}

void MainMenuScreen::RegisterButton ( int x, int y, int width, int height,
									  char *caption, char *tooltip, char *newname ) {
	EclRegisterButton ( x, y, width, height, caption, tooltip, newname );
	char *name = new char [strlen (newname) + 1];
	UplinkSafeStrcpy( name, newname );
	this->interface_buttons->PutData( name );
}

void MainMenuScreen::RegisterButton ( int x, int y, int width, int height,
									  char *caption, char *newname ) {
	EclRegisterButton ( x, y, width, height, caption, newname );
	char *name = new char [strlen (newname) + 1];
	UplinkSafeStrcpy( name, newname );
	this->interface_buttons->PutData( name );
}
