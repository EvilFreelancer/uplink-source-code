#ifdef WIN32
#include <windows.h>
#endif

#include <stdio.h>

#include <GL/gl.h>

//#define USE_FTGL
//#define USE_GLTT

#include <map>
#include <string>

#include "gucci.h"
#include "gucci_internal.h"
#include "tosser.h"

#ifdef USE_FTGL
#include <FTGL/ftgl.h>

static std::map<int, FTGLBitmapFont *> fonts;

// FTGL expects UTF-8, while the game edits and stores single-byte strings.
static std::wstring FontText(const char *text)
{
    std::wstring result;
    while (*text) result += static_cast<unsigned char>(*text++);
    return result;
}
//static std::map<int, FTGLPixmapFont *> fonts;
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
		FTGLBitmapFont *font = fonts[STYLE];
		//FTGLPixmapFont *font = fonts[STYLE];
        glRasterPos2i(x, y);
		font->Render(FontText(text).c_str());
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
    float llx, lly, llz, urx, ury, urz;
    fonts[STYLE]->BBox( FontText(text).c_str(), llx, lly, llz, urx, ury, urz );
    return (int)(fabs(llx - urx) / gciUi.x + 0.5);
#endif
  }
    else 
    return GciFallbackTextWidth( text, STYLE );
}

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
        int pointSize = int (size * 72.0 / 96.0 + 0.5);
        
        FTGLBitmapFont *font = new FTGLBitmapFont(filename);
        //FTGLPixmapFont *font = new FTGLPixmapFont(filename);
        if (font->Error() != 0 || !font->FaceSize(static_cast<unsigned>(pointSize * gciUi.y + 0.5f), 96)) {
            delete font;
            return false;
        }
#endif // USE_FTGL
            
        GciDeleteTrueTypeFont(index);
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
    for (map<int, FTGLBitmapFont *>::iterator x = fonts.begin(); x != fonts.end(); x++)
    //for (map<int, FTGLPixmapFont *>::iterator x = fonts.begin(); x != fonts.end(); x++)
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

#ifdef USE_GLTT
	// Added to kill the remaining memory leaks, not needed, could be removed if a updated library come and this function is not in.
	//FTEngine::destroyStaticEngine();
#endif

}
