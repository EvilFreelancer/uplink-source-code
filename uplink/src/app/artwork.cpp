#ifdef WIN32
#include <windows.h>
#endif
#include <GL/gl.h>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include "gucci.h"
#include "gucci_internal.h"
#include "artwork.h"
#include "localization.h"

namespace {
struct Point { float x, y; };

void stroke(std::initializer_list<Point> points)
{
    glBegin(GL_LINE_STRIP);
    for (Point p : points) glVertex2f(p.x, p.y);
    glEnd();
}

void arc(float x, float y, float radius, float from, float to)
{
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 64; ++i) {
        float a = from + (to - from) * i / 64;
        glVertex2f(x + radius * std::cos(a), y + radius * std::sin(a));
    }
    glEnd();
}

void label(int centre, int baseline, const char *text, int style = HELVETICA_10)
{
    GciDrawLiteral(centre - GciLiteralWidth(text, style) / 2, baseline, text, style);
}

void tile(int w, int h, bool cyan, bool hover, bool pressed)
{
    float light = pressed ? .33f : hover ? .18f : 0;
    glBegin(GL_QUADS);
    if (cyan) glColor3f(.03f, .52f + light, .62f + light);
    else glColor3f(.14f + light, .25f + light, .58f + light);
    glVertex2i(0, 0);
    if (cyan) glColor3f(.18f, .77f + light, .88f + light);
    else glColor3f(.32f + light, .51f + light, .92f + light);
    glVertex2i(w, 0);
    if (cyan) glColor3f(.02f, .48f + light, .56f + light);
    else glColor3f(.1f + light, .17f + light, .48f + light);
    glVertex2i(w, h);
    if (cyan) glColor3f(.13f, .75f + light, .87f + light);
    else glColor3f(.03f + light, .05f + light, .29f + light);
    glVertex2i(0, h);
    glEnd();
    glColor4f(.6f, .83f, 1, .6f);
    glBegin(GL_LINE_STRIP);
    glVertex2f(.5f, h); glVertex2f(.5f, .5f); glVertex2f(w, .5f);
    glEnd();
    glColor4f(.01f, .06f, .26f, .8f);
    glBegin(GL_LINE_STRIP);
    glVertex2f(w - .5f, 0); glVertex2f(w - .5f, h - .5f); glVertex2f(0, h - .5f);
    glEnd();
}

void login(bool password, bool ru)
{
    tile(220, password ? 110 : 120, true, false, false);
    glColor4f(.68f, .92f, .98f, .22f);
    arc(154, 23, 114, 2.0f, 3.4f);
    arc(154, 23, 72, 1.7f, 3.6f);
    glColor3f(.005f, .18f, .24f);
    if (password) {
        label(110, 35, ru ? "Введите пароль" : "Enter Password to continue", GCI_PANEL_TITLE);
        glRecti(36, 64, 185, 82);
    } else {
        label(110, 24, ru ? "Вход в систему" : "User authorisation required", GCI_PANEL_TITLE);
        GciDrawLiteral(10, 66, ru ? "Имя" : "Name", HELVETICA_12);
        GciDrawLiteral(10, 92, ru ? "Код" : "Code", HELVETICA_12);
        glRecti(57, 53, 208, 71);
        glRecti(57, 79, 208, 97);
    }
}

void menuIcon(const char *name, bool hover, bool pressed)
{
    tile(32, 32, false, hover, pressed);
    if (pressed) glColor3f(.06f,.11f,.36f);
    else if (hover) glColor3f(.84f,.92f,1);
    else glColor3f(.47f,.65f,1);
    if (!strcmp(name, "newgame.tif")) {
        stroke({{7,25},{7,11},{12,6},{24,6},{24,25},{7,25}});
        stroke({{7,11},{12,11},{12,6}});
    } else if (!strcmp(name, "loadgame.tif")) {
        stroke({{18,13},{18,7},{3,7},{3,24},{18,24},{18,20}});
        stroke({{7,7},{7,12},{14,12},{14,7}});
        stroke({{11,15},{21,15},{21,11},{30,17},{21,24},{21,19},{11,19},{11,15}});
    } else if (!strcmp(name, "options.tif")) {
        arc(13, 13, 9.5f, 0, 6.284f);
        stroke({{21,18},{29,26},{26,29},{18,21}});
    } else if (!strcmp(name, "exitgame.tif")) {
        stroke({{4,5},{25,5},{25,21},{30,21},{21,30},{12,21},{17,21},{17,13},{4,13},{4,5}});
    } else if (!strcmp(name, "gameoptions.tif")) {
        stroke({{8,8},{24,8},{24,24},{8,24},{8,8}});
        for (int i = 11; i <= 19; i += 4) glRecti(i,i,i+2,i+2);
    } else if (!strcmp(name, "graphicsoptions.tif")) {
        stroke({{6,10},{16,4},{26,10},{26,22},{16,28},{6,22},{6,10},{16,16},{26,10}});
        stroke({{16,16},{16,28}});
        stroke({{11,25},{11,13},{21,7}});
    } else if (!strcmp(name, "soundoptions.tif")) {
        stroke({{4,14},{10,14},{19,5},{19,27},{10,18},{4,18},{4,14}});
        arc(20,16,5,-.83f,.83f); arc(20,16,9,-.83f,.83f);
    } else if (!strcmp(name, "networkoptions.tif")) {
        stroke({{3,4},{12,4},{12,12},{3,12},{3,4}});
        stroke({{20,18},{28,18},{28,26},{20,26},{20,18}});
        stroke({{7,15},{7,22},{17,22}});
    } else {
        stroke({{5,23},{16,6},{22,6},{22,26},{16,26},{16,21},{8,21}});
        stroke({{12,16},{17,16},{17,10}});
    }
}

bool hudIcon(const char *file, bool hover, bool pressed)
{
    const bool speed = !strncmp(file, "speed", 5);
    const bool dish = !strcmp(file, "software.tif");
    const bool envelope = !strcmp(file, "email.tif") || !strcmp(file, "newmail.tif");
    if (!speed && !dish && !envelope && strcmp(file, "hardware.tif") && strcmp(file, "memory.tif") &&
        strcmp(file, "status.tif") && strcmp(file, "finance.tif") && strcmp(file, "mission.tif")) return false;
    int size = speed ? 15 : dish ? 53 : 24;
    tile(size, size, false, hover, pressed);
    if (pressed) glColor3f(.06f,.11f,.36f);
    else if (hover) glColor3f(.84f,.92f,1);
    else glColor3f(.47f,.65f,1);
    if (speed) {
        const int count = file[5] - '0';
        if (!count) { glRecti(4,4,6,11); glRecti(9,4,11,11); }
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < count; ++i) {
            float x = 5 - 1.6f * (count - 1) + i * 3.2f;
            glVertex2f(x,3); glVertex2f(x+4,7.5f); glVertex2f(x,12);
        }
        glEnd();
    } else if (dish) {
        arc(32,16,22,1.14f,3.8f); arc(44,7,30,1.36f,3.27f);
        stroke({{11,25},{5,49},{22,49},{26,41}});
        stroke({{15,11},{41,11},{42,36}}); stroke({{22,31},{45,7}});
        stroke({{14,3},{10,15},{10,26},{16,34},{24,40},{35,42},{49,37}});
    } else if (envelope) {
        stroke({{3,9},{21,9},{21,19},{3,19},{3,9},{12,16},{21,9}});
        stroke({{3,19},{9,14}}); stroke({{15,14},{21,19}});
        if (file[0] == 'n') stroke({{3,9},{12,3},{21,9}});
    } else if (!strcmp(file, "hardware.tif")) {
        stroke({{6,4},{18,4},{18,16},{6,16},{6,4}});
        glRecti(8,6,16,14); glRecti(5,18,19,20);
    } else if (!strcmp(file, "memory.tif")) {
        stroke({{4,4},{20,4},{20,20},{4,20},{4,4}});
        stroke({{7,4},{7,11},{17,11},{17,4}}); glRecti(9,6,11,9);
    } else if (!strcmp(file, "status.tif")) {
        arc(12,9,5,0,6.284f); arc(12,22,7,3.14f,6.284f);
        stroke({{5,8},{2,11},{2,14},{5,17}}); stroke({{19,8},{22,11},{22,14},{19,17}});
    } else if (!strcmp(file, "finance.tif")) {
        label(12,18,"$",HELVETICA_18);
    } else {
        stroke({{5,9},{10,4},{19,4},{19,19},{5,19},{5,9},{10,9},{10,4}});
        for (int i = 11; i <= 16; i += 2) glRecti(7,i,17,i+1);
    }
    return true;
}

void draw(const char *file, Image *image, bool hover, bool pressed)
{
    const bool ru = Localization::IsRussian();
    if (!strncmp(file, "hud/", 4) && hudIcon(file + 4, hover, pressed)) return;
    if (!strcmp(file, "close.tif") || !strcmp(file, "up.tif") || !strcmp(file, "down.tif")) {
        const bool close = file[0] == 'c';
        const int size = close ? 13 : 15;
        tile(size, size, false, hover, pressed);
        if (pressed) glColor3f(.06f,.11f,.36f);
        else if (hover) glColor3f(.84f,.92f,1);
        else glColor3f(.55f,.72f,1);
        glLineWidth(1.5f * gciUi.x);
        if (close) {
            stroke({{3,3},{10,10}}); stroke({{3,10},{10,3}});
        } else if (file[0] == 'u') {
            stroke({{3,10},{7.5f,5},{12,10}});
        } else {
            stroke({{3,5},{7.5f,10},{12,5}});
        }
        return;
    }
    if (!strcmp(file, "userid.tif") || !strcmp(file, "passwordscreen.tif")) {
        login(file[0] == 'p', ru);
    } else if (!strcmp(file, "proceed.tif")) {
        tile(80, 15, true, hover, pressed);
        glColor3f(.01f,.16f,.22f);
        label(40, 11, ru ? "Продолжить" : "Proceed", HELVETICA_12);
    } else if (!strcmp(file, "accessdenied.tif") || !strcmp(file, "accessgranted.tif")) {
        bool granted = !strcmp(file, "accessgranted.tif");
        glColor3f(1,1,1); glRecti(0,0,100,20);
        glColor3f(0,0,0); glRecti(1,1,99,19);
        glColor3f(granted ? .2f : 1, granted ? 1 : .25f, .2f);
        const char *status = ru ? (granted ? "Доступ открыт" : "Доступ закрыт")
                                : (granted ? "Access Granted" : "Access Denied");
        label(50,14, status, HELVETICA_12);
    } else if (!strncmp(file, "mainmenu/", 9) && image->Width() == 32 && image->Height() == 32) {
        menuIcon(file + 9, hover, pressed);
    } else if (!strcmp(file, "mainmenu/optionno.tif")) {
        glColor3f(.82f,.86f,1);
        stroke({{2,2},{13,2},{13,13},{2,13},{2,2}});
        if (pressed) { glColor3f(1,1,1); glLineWidth(2*gciUi.x); stroke({{2,7},{6,12},{14,1}}); }
    } else if (ru && !strcmp(file, "mainmenu/newpatch.tif")) {
        glColor3f(.5f,.7f,1);
        label(202,32,"Найдено обновление",HELVETICA_18);
    } else {
        image->Draw(0,0);
        if (!strncmp(file, "start/", 6)) {
            glColor3f(0,0,0);
            if (!strncmp(file+6,"localhost_",10)) {
                glRecti(0,0,64,13); glRecti(0,66,64,79);
                glColor3f(1,1,1); label(32,10,ru ? "Агент" : "user"); label(32,76,ru ? "[Этот ПК]" : "[Localhost]");
            } else if (!strcmp(file+6,"gateway.tif")) {
                glRecti(0,66,64,80); glColor3f(1,1,1); label(32,77,ru ? "[Шлюз]" : "[Gateway]");
            } else if (!strcmp(file+6,"publicaccessserver.tif")) {
                glRecti(0,69,100,100); glColor3f(1,1,1);
                label(50,81,"Uplink Public"); label(50,94,"Access Server");
            }
        } else if (ru && !strncmp(file,"mainmenu/team",13)) {
            struct Credit { int x,y,w; const char *first, *second; };
            const Credit titles[] = {{63,61,92,"Первый", "из детей"}, {19,12,75,"Блаженное","неведение"},
                                     {74,66,80,"Любовь и","ненависть"}, {60,20,88,"Счастье","в рабстве"}};
            int i = file[13] - '1';
            if (i < 0 || i > 3) return;
            const Credit &t = titles[i];
            glColor3f(0,0,0); glRecti(t.x,t.y,t.x+t.w,t.y+34);
            glColor3f(.42f,.6f,1); label(t.x+t.w/2,t.y+13,t.first,HELVETICA_12);
            label(t.x+t.w/2,t.y+28,t.second,HELVETICA_12);
        }
    }
}
} // namespace

void DrawInterfaceArt(const char *resource, Image *image, int x, int y, bool hover, bool pressed)
{
    if (strncmp(resource, "graphics/", 9)) {
        image->Draw(x,y);
        return;
    }
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glPushMatrix();
    glTranslatef(x, y, 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(gciUi.x);
    draw(resource+9, image, hover, pressed);
    glPopMatrix();
    glPopAttrib();
}
