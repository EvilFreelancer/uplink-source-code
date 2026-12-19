#ifdef WIN32
#include <windows.h>
#endif

#include <stdio.h>

#include <GL/gl.h>

//#define USE_FTGL
//#define USE_GLTT

#include <algorithm>
#include <map>
#include <string>

#include "gucci.h"
#include "gucci_internal.h"
#include "tosser.h"

#ifdef USE_FTGL
#include <FTGL/ftgl.h>
#include <SDL.h>
#include "app/localization.h"

static std::map<int, FTGLPixmapFont *> fonts;

static std::map<int, FTGLPixmapFont *> interfaceFonts;

#endif // USE_FTGL

#ifdef USE_GLTT
#  ifdef WIN32
#include <FTFace.h>
#include <FTEngine.h>
#include <GLTTBitmapFont.h>
#  else
#include <gltt/FTFace.h>
#include <gltt/FTEngine.h>
#include <gltt/GLTTBitmapFont.h>
#  endif

static std::map<int, GLTTBitmapFont *> fonts;
#endif // USE_GLTT

#include <math.h>

using namespace std;

#include "mmgr.h"

#ifdef USE_GLTT
static BTree<FTFace *> faces;
#endif

int  gci_defaultfont = HELVETICA_12;
bool gci_truetypeenabled = false;

void GciSetDefaultFont ( int STYLE )
{

	gci_defaultfont = STYLE;

}

void GciDrawText ( int x, int y, char *text )
{

	GciDrawText ( x, y, text, gci_defaultfont );

}

int GciTextWidth ( char *text )
{
	
	return GciTextWidth ( text, gci_defaultfont );

}

void GciEnableTrueTypeSupport ()
{

	gci_truetypeenabled = true;

}

void GciDisableTrueTypeSupport ()
{

	gci_truetypeenabled = false;

}

bool GciRegisterTrueTypeFont( const char *filename )
{
    return true;
}

bool GciUnregisterTrueTypeFont( const char *filename )
{
    return true;
}

#ifdef USE_GLTT
static FTFace * RegisterFace( const char *familyname, const char *filename )
{
    if (faces.GetData(familyname))
        return faces.GetData(familyname);
    
    FTFace *face = new FTFace();
    if (!face->open(filename)) {
        delete face;
        return NULL;
    }
    faces.PutData(familyname, face);
    return face;
}

static void UnregisterFace( const char *familyname )
{
    FTFace *face = faces.GetData(familyname);
    if (face) {
        faces.RemoveData(familyname);
        delete face;
    }
}


#endif

void GciDrawText ( int x, int y, char *text, int STYLE )
{

    if ( gci_truetypeenabled && fonts[STYLE] ) {
            
        // Use true type fonts
#ifdef USE_GLTT        
        GLTTBitmapFont *font = fonts[STYLE];
        font->output( x, y, text );
#endif // USE_GLTT
#ifdef USE_FTGL
        GciDrawLiteral(x, y, Localization::Display(text).c_str(), STYLE);
#endif // USE_FTGL

        }
    else {
      GciFallbackDrawText( x, y, text, STYLE );
    }
}

int GciTextWidth ( char *text, int STYLE )
{
  if (fonts[STYLE]) {
#ifdef USE_GLTT
        return fonts[STYLE]->getWidth(text);
#endif
#ifdef USE_FTGL
    return GciLiteralWidth(Localization::Display(text).c_str(), STYLE);
#endif
  }
    else 
    return GciFallbackTextWidth( text, STYLE );
}

#ifdef USE_FTGL
static FTFont *DisplayFont(int style, const std::wstring &text)
{
    // Keep Dungeon for English headings. Its wide glyphs do not fit the
    // original text boxes at a readable size, especially in the login panel.
    if (style == GCI_PANEL_TITLE)
        return interfaceFonts[HELVETICA_18] ? interfaceFonts[HELVETICA_18] : fonts[HELVETICA_12];
    if (!fonts[style]) style = gci_defaultfont;
    if (!interfaceFonts[style]) return fonts[style];
    if (style == HELVETICA_18 && !Localization::IsRussian() &&
        std::all_of(text.begin(), text.end(), [](wchar_t c) { return c < 128; }))
        return fonts[style];
    return interfaceFonts[style];
}

void GciDrawLiteral(int x, int y, const char *text, int style)
{
    if (!text || !*text) return;
    const std::wstring glyphs = Localization::Glyphs(text);
    FTFont *font = DisplayFont(style, glyphs);
    if (!font) return;
    glRasterPos2i(x, y);
    font->Render(glyphs.c_str());
}

int GciLiteralWidth(const char *text, int style)
{
    if (!text || !*text) return 0;
    const std::wstring glyphs = Localization::Glyphs(text);
    FTFont *font = DisplayFont(style, glyphs);
    return font ? int(font->Advance(glyphs.c_str()) / gciUi.x + 0.5f) : 0;
}
#endif

bool GciLoadTrueTypeFont ( int index, char *fontname, char *filename, int size )
{

    if (gci_truetypeenabled) {
#ifdef USE_GLTT
        FTFace *face = RegisterFace( fontname, filename );
        
        if (!face)
            return false;
        
        int pointSize = int (size * 72.0 / 96.0 + 0.5);
        
        GLTTBitmapFont *font = new GLTTBitmapFont(face);

        if (!font->create(pointSize)) {
            delete font;
            return false;
        }
#endif // USE_GLTT
#ifdef USE_FTGL
        FTGLPixmapFont *font = new FTGLPixmapFont(filename);
        const int dungeonSize = index == HELVETICA_18 ? size + 1 : size;
        if (font->Error() || !font->FaceSize(unsigned(dungeonSize * gciUi.y + 0.5f), 72)) {
            delete font;
            return false;
        }
#endif // USE_FTGL
            
        char *base = SDL_GetBasePath();
        const std::string path = std::string(base ? base : "") + "NotoSansDisplay-CondensedMedium.ttf";
        SDL_free(base);
        FTGLPixmapFont *localized = new FTGLPixmapFont(path.c_str());
        const unsigned pixels = unsigned((size + (size < 11 ? 2 : 1)) * gciUi.y + 0.5f);
        if (localized->Error() || !localized->FaceSize(pixels, 72)) {
            if (Localization::RussianAvailable())
                fprintf(stderr, "Cannot load interface font %s; using English for this session.\n", path.c_str());
            Localization::DisableRussian();
            delete localized;
            localized = NULL;
        }
        GciDeleteTrueTypeFont(index);
        interfaceFonts[index] = localized;
        fonts[index] = font;

        return true;
    }
    else {
        printf ( "GciLoadTrueTypeFont called, but truetypes are not enabled\n" );
        return false;
    }
}

void GciDeleteTrueTypeFont ( int index )
{
#ifdef USE_FTGL
    delete interfaceFonts[index];
    interfaceFonts[index] = NULL;
    if (fonts[index]) 
        delete fonts[index];
#endif

#ifdef USE_GLTT
  // FTGL's destructor hangs, for some reason!
    delete fonts[index];
#endif
    fonts[index] = NULL;
}

void GciDeleteAllTrueTypeFonts ()
{
    // Delete all the frickin' fonts
#ifdef USE_GLTT    
    for (map<int, GLTTBitmapFont *>::iterator x = fonts.begin(); x != fonts.end(); x++)
        GciDeleteTrueTypeFont(x->first);
#else
    for (map<int, FTGLPixmapFont *>::iterator x = fonts.begin(); x != fonts.end(); x++)
        GciDeleteTrueTypeFont(x->first);
#endif
#ifdef USE_GLTT

    DArray <FTFace *> *thefaces = faces.ConvertToDArray ();
    
    for ( int id = 0; id < thefaces->Size (); ++id ) {
        if ( thefaces->ValidIndex (id) ) {

            FTFace *theface = thefaces->GetData (id);
            delete theface;

        }
    }

    // Delete the structures

    delete thefaces;
    faces.Empty ();
#endif
    fonts.clear ();
    interfaceFonts.clear();

#ifdef USE_GLTT
	// Added to kill the remaining memory leaks, not needed, could be removed if a updated library come and this function is not in.
	//FTEngine::destroyStaticEngine();
#endif

}
