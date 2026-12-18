#if !defined __GUCCI_INTERNAL_H
#define __GUCCI_INTERNAL_H

#include "ui_scale.h"

extern GciUiScale gciUi;

void GciFallbackDrawText ( int x, int y, char *text, int STYLE );
int GciFallbackTextWidth ( char *text, int STYLE );

#endif
