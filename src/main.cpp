#include "raylib.h"
#include <cstdlib>
#include <ctime>
#include<cmath>
#include <cstring>
#include <cstdio>
// ============================================================
// Snake - C++ beginner/intermediate project using raylib
// Rules requested by the user:
// 1) Main menu: START / SETTING
// 2) Setting: snake color / food color / background color
// 3) Game: level + EXP + score
// 4) Food: three randomized reward tiers (20 / 100 / 200 base EXP),
//    with rewards and required EXP scaling by 1.5x every 10 levels.
// 5) Outer walls only:
//      Level 1-49  : all four walls closed
//      Level 50-69 : top/bottom open (wrap), left/right closed
//      Level 70-99 : all four sides open (wrap)
// 6) Game Over screen: Play Again / Exit + level/score records
// 7) Level 100: Victoria screen + Play Again / Exit + records
// ============================================================

// The UI is authored on a 1000x700 design canvas. The actual window starts
// larger, and the complete interface is uniformly scaled to fit the window.
const int BASE_SCREEN_WIDTH = 1000;
const int BASE_SCREEN_HEIGHT = 700;
const int SCREEN_WIDTH = 1200;
const int SCREEN_HEIGHT = 800;

// Resolve bundled resources relative to the executable, not the process working directory.
const char* GetAssetPath(const char* fileName)
{
#ifdef __ANDROID__
    return TextFormat("%s", fileName);     // APK assets root
#else
    return TextFormat("%sassets/%s", GetApplicationDirectory(), fileName);
#endif
}

float GetUIScale()
{
    const float scaleX = (float)GetScreenWidth() / (float)BASE_SCREEN_WIDTH;
    const float scaleY = (float)GetScreenHeight() / (float)BASE_SCREEN_HEIGHT;
    const float scale = std::fmin(scaleX, scaleY);
    return (scale > 0.0f) ? scale : 1.0f;
}

Vector2 GetUIOffset()
{
    const float scale = GetUIScale();
    return Vector2{
        ((float)GetScreenWidth() - BASE_SCREEN_WIDTH * scale) * 0.5f,
        ((float)GetScreenHeight() - BASE_SCREEN_HEIGHT * scale) * 0.5f
    };
}

// Convert real window mouse coordinates back to the original 1000x700 UI.
Vector2 GetUIMousePosition()
{
    const Vector2 mouse = GetMousePosition();
    const Vector2 offset = GetUIOffset();
    const float scale = GetUIScale();
    return Vector2{ (mouse.x - offset.x) / scale,
                    (mouse.y - offset.y) / scale };
}

Camera2D GetUICamera()
{
    Camera2D camera = { GetUIOffset(), Vector2{ 0.0f, 0.0f }, 0.0f, GetUIScale() };
    return camera;
}

const int BOARD_X =10;
const int BOARD_Y = 110;
const int CELL_SIZE = 20;
const int BOARD_COLS = 49;
const int BOARD_ROWS = 26;
const int BOARD_WIDTH = BOARD_COLS * CELL_SIZE;
const int BOARD_HEIGHT = BOARD_ROWS * CELL_SIZE;
int expRequired=10;
const int MAX_SNAKE = 400;
const int MAX_HP = 100;                 // starting maximum HP
const int HP_UPGRADE_AMOUNT = 10;       // each HP point adds 10 maximum HP
const int DAMAGE_UPGRADE_AMOUNT = 1;    // each Damage point adds 1 arrow damage
const int LEVEL_UP_POINTS_PER_LEVEL = 3;
const float MOVE_TIME = 0.17f;
Texture2D gButtonFrame;
Font gFont;        // English font (Poppins)
Font gFontFa;      // Persian font (DejaVu Sans Bold)
enum Language { LANG_EN = 0, LANG_FA = 1 };
Language gLang = LANG_EN;

enum SnakeSkin { SKIN_CLASSIC = 0, SKIN_GREEN = 1 };
SnakeSkin gSkin = SKIN_CLASSIC;

Texture2D gSkinHeadTex;
Texture2D gSkinBodyTex;
Texture2D gSkinFlameTex;
Texture2D gSkinGlowTex;
bool gSkinArt = false;                       // true when all skin images were found
const float SKIN_HEAD_ANCHOR_X = 87.0f;      // neck point inside SkinHead.png
const float SKIN_HEAD_ANCHOR_Y = 64.0f;
Image gSkinImg[4];                           // untouched originals: head, body, flame, glow
Color gSkinRim   = { 170, 245, 70, 255 };    // neon outline of the body tube
Color gSkinUnder = { 8, 42, 10, 255 };       // dark base of the body tube
const float SKIN_ART_HUE = 98.6f;            // dominant hue of the artwork (degrees)

// fontMode: -1 = font of the current language, 0 = English font, 1 = Persian font
const Font& PickFont(int fontMode)
{
    int m = (fontMode < 0) ? (int)gLang : fontMode;
    return (m == LANG_FA) ? gFontFa : gFont;
}

void DrawTextClean(const char* text,int x,int y,int size,Color color,int fontMode=-1)
{
    DrawTextEx(PickFont(fontMode),text,Vector2{(float)x,(float)y},(float)size,1.0f,color);
}

int MeasureTextClean(const char* text,int size,int fontMode=-1)
{
    return (int)MeasureTextEx(PickFont(fontMode),text,(float)size,1.0f).x;
}

void DrawTextCentered(const char* text,int centerX,int y,int size,Color color,int fontMode=-1)
{
    DrawTextClean(text,centerX-MeasureTextClean(text,size,fontMode)/2,y,size,color,fontMode);
}

// ------------------------------------------------------------
// Languages / translations
// Persian strings are stored already shaped (joined letters) and in
// visual left-to-right order, because raylib does not shape Arabic script.
// The file stays pure ASCII (octal escapes), so the editor encoding is safe.
// ------------------------------------------------------------
enum TextId
{
    TXT_START,
    TXT_ABILITY,
    TXT_EXIT,
    TXT_SETTINGS,
    TXT_SETTING_TITLE,
    TXT_SNAKE_COLOR,
    TXT_FOOD_COLOR,
    TXT_BG_COLOR,
    TXT_GREEN,
    TXT_RED,
    TXT_BLUE,
    TXT_YELLOW,
    TXT_PURPLE,
    TXT_ICE,
    TXT_WHITE,
    TXT_BLACK,
    TXT_GRAY,
    TXT_DARK_BLUE,
    TXT_DARK_GREEN,
    TXT_BACK,
    TXT_PROFILE,
    TXT_LANGUAGE,
    TXT_PLAY_AGAIN,
    TXT_MENU,
    TXT_GAME_OVER,
    TXT_VICTORIA,
    TXT_REACHED_100,
    TXT_LEVEL,
    TXT_SCORE,
    TXT_BEST_LEVEL,
    TXT_BEST_SCORE,
    TXT_EXP,
    TXT_ARROW_KEYS,
    TXT_TOP_BOTTOM_OPEN,
    TXT_ALL_SIDES_OPEN,
    TXT_PREVIEW_TITLE,
    TXT_PREVIEW_NOTE,
    TXT_SKIN,
    TXT_NAME,
    TXT_NAME_HINT,
    TXT_PHOTO_HINT,
    TXT_PLAYER,
    TXT_SHOOT_HINT,
    TXT_ENEMY_WARNING,
    TXT_BOSS,
    TXT_BOSS_WARNING,
    TXT_FIRE_SNAKE,
    TXT_ICE_SNAKE,
    TXT_POISON_SNAKE,
    TXT_LOCKED,
    TXT_UNLOCKED,
    TXT_UNLOCK,
    TXT_UNLOCK_COST,
    TXT_NEED_MORE,
    TXT_ACH_SNAKE_KILLER,
    TXT_ACH_VIPER_HUNTER,
    TXT_ACH_SERPENT_NIGHTMARE,
    TXT_ACH_DRAGON_SLAYER,
    TXT_COUNT
};

const char* TEXTS[TXT_COUNT][2] =
{
    { "START", "\357\273\211\357\273\255\357\272\256\357\272\267" },  // fa: id TXT_START
    {"ABILITY","\357\257\275\357\257\276\357\272\216\357\273\247\357\272\215\357\273\256\357\272\227"},
    { "EXIT", "\357\272\235\357\273\255\357\272\256\357\272\247" },  // fa: id TXT_EXIT
    { "SETTINGS", "\357\272\225\357\272\216\357\273\244\357\257\277\357\273\210\357\273\250\357\272\227" },  // fa: id TXT_SETTINGS
    { "SETTING", "\357\272\225\357\272\216\357\273\244\357\257\277\357\273\210\357\273\250\357\272\227" },  // fa: id TXT_SETTING_TITLE
    { "Snake Color", "\357\272\255\357\272\216\357\273\243 \357\256\223\357\273\247\357\272\255" },  // fa: id TXT_SNAKE_COLOR
    { "Food Color", "\357\272\215\357\272\254\357\273\217 \357\256\223\357\273\247\357\272\255" },  // fa: id TXT_FOOD_COLOR
    { "Background Color", "\357\273\252\357\273\250\357\257\277\357\273\243\357\272\257 \357\256\223\357\273\247\357\272\255" },  // fa: id TXT_BG_COLOR
    { "GREEN", "\357\272\260\357\272\222\357\272\263" },  // fa: id TXT_GREEN
    { "RED", "\357\272\260\357\273\243\357\272\256\357\273\227" },  // fa: id TXT_RED
    { "BLUE", "\357\257\275\357\272\221\357\272\201" },  // fa: id TXT_BLUE
    { "YELLOW", "\357\272\251\357\272\255\357\272\257" },  // fa: id TXT_YELLOW
    { "PURPLE", "\357\272\266\357\273\224\357\273\250\357\272\221" },  // fa: id TXT_PURPLE
    { "ICE", "\357\257\275\357\272\250\357\257\276" },  // fa: id TXT_ICE
    { "WHITE", "\357\272\252\357\257\277\357\273\224\357\272\263" },  // fa: id TXT_WHITE
    { "BLACK", "\357\273\251\357\272\216\357\257\277\357\272\263" },  // fa: id TXT_BLACK
    { "GRAY", "\357\257\275\357\272\263\357\273\256\357\273\203" },  // fa: id TXT_GRAY
    { "DARK BLUE", "\357\273\251\357\272\256\357\257\277\357\272\227 \357\257\275\357\272\221\357\272\201" },  // fa: id TXT_DARK_BLUE
    { "DARK GREEN", "\357\273\251\357\272\256\357\257\277\357\272\227 \357\272\260\357\272\222\357\272\263" },  // fa: id TXT_DARK_GREEN
    { "BACK", "\357\272\226\357\272\270\357\256\224\357\272\257\357\272\216\357\272\221" },  // fa: id TXT_BACK
    { "PROFILE", "\357\273\236\357\257\276\357\272\216\357\273\223\357\273\255\357\272\256\357\255\230" },  // fa: id TXT_PROFILE
    { "LANGUAGE", "\357\273\245\357\272\216\357\272\221\357\272\257" },  // fa: id TXT_LANGUAGE
    { "PLAY AGAIN", "\357\273\251\357\272\255\357\272\216\357\272\221\357\273\255\357\272\251 \357\257\274\357\272\257\357\272\216\357\272\221" },  // fa: id TXT_PLAY_AGAIN
    { "MENU", "\357\273\256\357\273\250\357\273\243" },  // fa: id TXT_MENU
    { "GAME OVER", "\357\257\274\357\272\257\357\272\216\357\272\221 \357\273\245\357\272\216\357\257\276\357\272\216\357\255\230" },  // fa: id TXT_GAME_OVER
    { "VICTORIA!", "!\357\257\274\357\272\257\357\273\255\357\272\256\357\257\277\357\255\230" },  // fa: id TXT_VICTORIA
    { "YOU REACHED LEVEL 100", "\357\257\274\357\272\252\357\257\277\357\272\263\357\272\255 100 \357\273\252\357\273\240\357\272\243\357\272\256\357\273\243 \357\273\252\357\272\221" },  // fa: id TXT_REACHED_100
    { "Level: %d", "%d :\357\273\252\357\273\240\357\272\243\357\272\256\357\273\243" },  // fa: id TXT_LEVEL
    { "Score: %d", "%d :\357\272\257\357\272\216\357\257\277\357\272\230\357\273\243\357\272\215" },  // fa: id TXT_SCORE
    { "Best Level: %d", "%d :\357\273\252\357\273\240\357\272\243\357\272\256\357\273\243 \357\273\246\357\257\276\357\272\256\357\272\230\357\273\254\357\272\221" },  // fa: id TXT_BEST_LEVEL
    { "Best Score: %d", "%d :\357\272\257\357\272\216\357\257\277\357\272\230\357\273\243\357\272\215 \357\273\246\357\257\276\357\272\256\357\272\230\357\273\254\357\272\221" },  // fa: id TXT_BEST_SCORE
    { "EXP: %d /%d", "%d / %d :\357\273\252\357\272\221\357\272\256\357\272\240\357\272\227" },  // fa: id TXT_EXP
    { "Arrow Keys = Move", "\357\257\275\357\272\230\357\273\254\357\272\237 \357\257\274\357\272\216\357\273\253\357\272\252\357\257\277\357\273\240\357\256\220 \357\272\216\357\272\221 \357\272\226\357\256\220\357\272\256\357\272\243" },  // fa: id TXT_ARROW_KEYS
    { "TOP/BOTTOM OPEN", "\357\272\226\357\272\263\357\272\215 \357\272\257\357\272\216\357\272\221 \357\273\246\357\257\277\357\257\276\357\272\216\357\255\230 \357\273\255 \357\273\273\357\272\216\357\272\221" },  // fa: id TXT_TOP_BOTTOM_OPEN
    { "ALL SIDES OPEN", "\357\272\226\357\272\263\357\272\215 \357\272\257\357\272\216\357\272\221 \357\272\216\357\273\253\357\272\255\357\272\215\357\273\256\357\257\276\357\272\251 \357\273\252\357\273\244\357\273\253" },  // fa: id TXT_ALL_SIDES_OPEN
    { "LIVE SNAKE PREVIEW", "\357\272\255\357\272\216\357\273\243 \357\273\251\357\272\252\357\273\247\357\272\257 \357\272\266\357\257\276\357\272\216\357\273\244\357\273\247" },  // fa: id TXT_PREVIEW_TITLE
    { "Same color is used in the game", "\357\272\226\357\272\264\357\273\253 \357\273\242\357\273\253 \357\257\274\357\272\257\357\272\216\357\272\221 \357\272\255\357\272\251 \357\256\223\357\273\247\357\272\255 \357\273\246\357\257\277\357\273\244\357\273\253" },  // fa: id TXT_PREVIEW_NOTE
    { "SKIN", "\357\273\246\357\257\277\357\256\221\357\272\263\357\272\215" },  // fa: id TXT_SKIN
    { "NAME:", ":\357\273\241\357\272\216\357\273\247" },  // fa: id TXT_NAME
    { "Type your name", "\357\272\252\357\257\277\357\272\264\357\257\276\357\273\256\357\273\250\357\272\221 \357\272\215\357\272\255 \357\272\251\357\273\256\357\272\247 \357\273\241\357\272\216\357\273\247" },  // fa: id TXT_NAME_HINT
    { "Drop a photo here", "\357\272\252\357\257\277\357\273\250\357\256\220 \357\272\216\357\273\253\357\272\255 \357\272\216\357\272\240\357\273\250\357\257\276\357\272\215 \357\272\215\357\272\255 \357\272\262\357\256\221\357\273\213" },  // fa: id TXT_PHOTO_HINT
    { "PLAYER", "\357\273\246\357\256\221\357\257\276\357\272\257\357\272\216\357\272\221" },  // fa: id TXT_PLAYER
    { "S = Shoot", "\357\256\217\357\257\277\357\273\240\357\272\267 = S" },  // fa: id TXT_SHOOT_HINT
    { "ENEMY SNAKES ARE COMING!", "!\357\272\252\357\273\250\357\257\276\357\272\201\357\257\275\357\273\243 \357\273\246\357\273\244\357\272\267\357\272\251 \357\257\274\357\272\216\357\273\253\357\272\255\357\272\216\357\273\243" },  // fa: id TXT_ENEMY_WARNING
    { "BOSS", "\357\272\262\357\257\277\357\272\213\357\272\255" },  // fa: id TXT_BOSS
    { "BOSS SNAKE APPEARS!", "!\357\272\252\357\272\267 \357\272\256\357\273\253\357\272\216\357\273\207 \357\272\262\357\257\277\357\272\213\357\272\255 \357\272\255\357\272\216\357\273\243" },  // fa: id TXT_BOSS_WARNING
    { "FIRE SNAKE", "\357\272\266\357\272\227\357\272\201 \357\272\255\357\272\216\357\273\243" },  // fa: id TXT_FIRE_SNAKE
    { "ICE SNAKE", "\357\272\246\357\257\276 \357\272\255\357\272\216\357\273\243" },  // fa: id TXT_ICE_SNAKE
    { "POISON SNAKE", "\357\273\242\357\272\263 \357\272\255\357\272\216\357\273\243" },  // fa: id TXT_POISON_SNAKE
    { "LOCKED", "\357\272\226\357\272\263\357\272\215 \357\273\236\357\273\224\357\273\227" },  // fa: id TXT_LOCKED
    { "UNLOCKED", "\357\273\251\357\272\252\357\272\267 \357\272\257\357\272\216\357\272\221" },  // fa: id TXT_UNLOCKED
    { "UNLOCK", "\357\273\245\357\272\251\357\272\256\357\256\220 \357\272\257\357\272\216\357\272\221" },  // fa: id TXT_UNLOCK
    { "Cost: %d points", "\357\272\257\357\272\216\357\257\277\357\272\230\357\273\243\357\272\215 %d :\357\273\252\357\273\250\357\257\276\357\272\260\357\273\253" },  // fa: id TXT_UNLOCK_COST
    { "Need %d more", "\357\272\226\357\272\263\357\272\215 \357\273\241\357\272\257\357\273\273 \357\272\256\357\256\225\357\257\276\357\272\251 \357\272\257\357\272\216\357\257\277\357\272\230\357\273\243\357\272\215 %d" },  // fa: id TXT_NEED_MORE
    { "Snake Killer", "\357\272\255\357\272\216\357\273\243\357\273\236\357\272\227\357\272\216\357\273\227" }, // Persian: Snake Killer
    { "Viper Hunter", "\357\257\275\357\273\214\357\273\223\357\272\215\357\257\275\357\255\274\357\272\255\357\272\216\357\256\221\357\272\267" }, // Persian: Viper Hunter
    { "Serpent Nightmare", "\357\272\255\357\272\216\357\273\243\357\272\261\357\273\256\357\272\221\357\272\216\357\256\220" }, // Persian: Serpent Nightmare
    { "Dragon Slayer", "\357\272\266\357\256\220\357\272\216\357\273\253\357\272\251\357\256\212\357\272\215" }, // Persian: Dragon Slayer
};

const char* FA_LANGUAGE_NAME = "\357\257\275\357\272\263\357\272\255\357\272\216\357\273\223";  // the word 'Farsi' in Persian

const char* Tr(TextId id)
{
    return TEXTS[id][gLang];
}

void SaveLanguage()
{
    SaveFileText("lang.cfg", (char*)(gLang == LANG_FA ? "1" : "0"));
}

void LoadLanguage()
{
    if (FileExists("lang.cfg"))
    {
        char* t = LoadFileText("lang.cfg");
        if (t != nullptr)
        {
            if (t[0] == '1') gLang = LANG_FA;
            UnloadFileText(t);
        }
    }
}

// ------------------------------------------------------------
// Player profile: name (typed) + photo (dropped on the window)
// The name may be Persian: letters are shaped/joined here at run time,
// like the translated texts. Saved in profile.cfg / profile_avatar.png.
// ------------------------------------------------------------
const int NAME_MAX_CHARS = 14;
int  gNameCp[NAME_MAX_CHARS + 1];
int  gNameLen = 0;
bool gNameFocus = false;
Texture2D gAvatarTex;
bool gAvatarLoaded = false;

struct FaForm { int base, iso, fin, ini, med; };
const FaForm FA_FORMS[] =
{
    { 0x0627, 0xFE8D, 0xFE8E, 0, 0 },
    { 0x0622, 0xFE81, 0xFE82, 0, 0 },
    { 0x0628, 0xFE8F, 0xFE90, 0xFE91, 0xFE92 },
    { 0x067E, 0xFB56, 0xFB57, 0xFB58, 0xFB59 },
    { 0x062A, 0xFE95, 0xFE96, 0xFE97, 0xFE98 },
    { 0x062B, 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C },
    { 0x062C, 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0 },
    { 0x0686, 0xFB7A, 0xFB7B, 0xFB7C, 0xFB7D },
    { 0x062D, 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4 },
    { 0x062E, 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8 },
    { 0x062F, 0xFEA9, 0xFEAA, 0, 0 },
    { 0x0630, 0xFEAB, 0xFEAC, 0, 0 },
    { 0x0631, 0xFEAD, 0xFEAE, 0, 0 },
    { 0x0632, 0xFEAF, 0xFEB0, 0, 0 },
    { 0x0698, 0xFB8A, 0xFB8B, 0, 0 },
    { 0x0633, 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4 },
    { 0x0634, 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8 },
    { 0x0635, 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC },
    { 0x0636, 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0 },
    { 0x0637, 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4 },
    { 0x0638, 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8 },
    { 0x0639, 0xFEC9, 0xFECA, 0xFECB, 0xFECC },
    { 0x063A, 0xFECD, 0xFECE, 0xFECF, 0xFED0 },
    { 0x0641, 0xFED1, 0xFED2, 0xFED3, 0xFED4 },
    { 0x0642, 0xFED5, 0xFED6, 0xFED7, 0xFED8 },
    { 0x06A9, 0xFB8E, 0xFB8F, 0xFB90, 0xFB91 },
    { 0x06AF, 0xFB92, 0xFB93, 0xFB94, 0xFB95 },
    { 0x0644, 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0 },
    { 0x0645, 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4 },
    { 0x0646, 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8 },
    { 0x0648, 0xFEED, 0xFEEE, 0, 0 },
    { 0x0647, 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC },
    { 0x06CC, 0xFBFC, 0xFBFD, 0xFBFE, 0xFBFF },
    { 0x0626, 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C },
    { 0x0621, 0xFE80, 0, 0, 0 },
};
const int FA_FORM_COUNT = (int)(sizeof(FA_FORMS) / sizeof(FA_FORMS[0]));

const FaForm* FindFaForm(int cp)
{
    for (int i = 0; i < FA_FORM_COUNT; i++)
        if (FA_FORMS[i].base == cp) return &FA_FORMS[i];
    return nullptr;
}

// Returns the character to store, or 0 when the key must be ignored.
int NormalizeNameChar(int cp)
{
    if (cp == 0x0643) cp = 0x06A9;                         // Arabic kaf  -> Persian kaf
    if (cp == 0x064A || cp == 0x0649) cp = 0x06CC;         // Arabic yeh  -> Persian yeh
    if (cp >= 0x06F0 && cp <= 0x06F9) cp = '0' + (cp - 0x06F0);   // Persian digits
    if (cp >= 0x0660 && cp <= 0x0669) cp = '0' + (cp - 0x0660);   // Arabic-Indic digits
    if (cp == 0x200C) return cp;                           // half space
    if (cp >= 32 && cp <= 126) return cp;
    if (FindFaForm(cp) != nullptr) return cp;
    return 0;
}

// joins one word (no half spaces inside); output is in logical order
int ShapePart(const int* p, int n, int* out)
{
    int m = 0;
    bool prevDual = false;
    for (int i = 0; i < n; )
    {
        int c = p[i];
        if (c == 0x0644 && i + 1 < n && (p[i + 1] == 0x0627 || p[i + 1] == 0x0622))
        {
            bool alef = (p[i + 1] == 0x0627);
            int iso = alef ? 0xFEFB : 0xFEF5;
            int fin = alef ? 0xFEFC : 0xFEF6;
            out[m++] = prevDual ? fin : iso;
            prevDual = false;
            i += 2;
            continue;
        }
        const FaForm* f = FindFaForm(c);
        bool nextJoins = false;
        if (f->ini != 0 && i + 1 < n)
        {
            const FaForm* g = FindFaForm(p[i + 1]);
            nextJoins = (g != nullptr && g->fin != 0);
        }
        bool pj = prevDual && (f->fin != 0);
        int glyph;
        if (pj && nextJoins) glyph = f->med;
        else if (pj)         glyph = f->fin;
        else if (nextJoins)  glyph = f->ini;
        else                 glyph = f->iso;
        out[m++] = glyph;
        prevDual = (f->ini != 0);
        i++;
    }
    return m;
}

bool NameHasPersian()
{
    for (int i = 0; i < gNameLen; i++)
        if (FindFaForm(gNameCp[i]) != nullptr) return true;
    return false;
}

// Converts logical characters to what must be drawn left-to-right.
// Persian words are joined and reversed; Latin/digit runs keep their order.
int BuildVisualName(const int* in, int len, int* out)
{
    bool hasFa = false;
    for (int i = 0; i < len; i++) if (FindFaForm(in[i]) != nullptr) hasFa = true;
    if (!hasFa)
    {
        int m = 0;
        for (int i = 0; i < len; i++) if (in[i] != 0x200C) out[m++] = in[i];
        return m;
    }

    int tokStart[NAME_MAX_CHARS + 2];
    int tokEnd[NAME_MAX_CHARS + 2];
    int tokType[NAME_MAX_CHARS + 2];            // 0 = Persian run, 1 = other run, 2 = space
    int tokCount = 0;
    for (int i = 0; i < len; )
    {
        int type;
        if (in[i] == ' ') type = 2;
        else if (FindFaForm(in[i]) != nullptr || in[i] == 0x200C) type = 0;
        else type = 1;
        int j = i + 1;
        if (type != 2)
        {
            while (j < len)
            {
                int t2;
                if (in[j] == ' ') t2 = 2;
                else if (FindFaForm(in[j]) != nullptr || in[j] == 0x200C) t2 = 0;
                else t2 = 1;
                if (t2 != type) break;
                j++;
            }
        }
        tokStart[tokCount] = i; tokEnd[tokCount] = j; tokType[tokCount] = type; tokCount++;
        i = j;
    }

    int m = 0;
    for (int t = tokCount - 1; t >= 0; t--)
    {
        if (tokType[t] != 0)
        {
            for (int i = tokStart[t]; i < tokEnd[t]; i++) out[m++] = in[i];
            continue;
        }
        // Persian run: split at half spaces, shape each part, reverse parts and glyphs
        int partStart[NAME_MAX_CHARS + 2];
        int partEnd[NAME_MAX_CHARS + 2];
        int partCount = 0;
        int s = tokStart[t];
        for (int i = tokStart[t]; i <= tokEnd[t]; i++)
        {
            if (i == tokEnd[t] || in[i] == 0x200C)
            {
                if (i > s) { partStart[partCount] = s; partEnd[partCount] = i; partCount++; }
                s = i + 1;
            }
        }
        for (int p = partCount - 1; p >= 0; p--)
        {
            int shaped[NAME_MAX_CHARS + 2];
            int n = ShapePart(in + partStart[p], partEnd[p] - partStart[p], shaped);
            for (int k = n - 1; k >= 0; k--) out[m++] = shaped[k];
        }
    }
    return m;
}

int EncodeUtf8(const int* cps, int n, char* out)
{
    int m = 0;
    for (int i = 0; i < n; i++)
    {
        int c = cps[i];
        if (c < 0x80) out[m++] = (char)c;
        else if (c < 0x800) { out[m++] = (char)(0xC0 | (c >> 6)); out[m++] = (char)(0x80 | (c & 0x3F)); }
        else { out[m++] = (char)(0xE0 | (c >> 12)); out[m++] = (char)(0x80 | ((c >> 6) & 0x3F)); out[m++] = (char)(0x80 | (c & 0x3F)); }
    }
    out[m] = '\0';
    return m;
}

int DecodeUtf8(const char* s, int* cps, int maxCount)
{
    int m = 0;
    const unsigned char* p = (const unsigned char*)s;
    while (*p && m < maxCount)
    {
        int c, extra;
        if (*p < 0x80)           { c = *p;        extra = 0; }
        else if ((*p & 0xE0) == 0xC0) { c = *p & 0x1F; extra = 1; }
        else if ((*p & 0xF0) == 0xE0) { c = *p & 0x0F; extra = 2; }
        else { p++; continue; }
        p++;
        for (int k = 0; k < extra && *p; k++) { c = (c << 6) | (*p & 0x3F); p++; }
        cps[m++] = c;
    }
    return m;
}

// Text to draw for the player name. fontMode: 0 = English font, 1 = Persian font.
void GetNameDisplay(char* outUtf8, int& fontMode)
{
    if (gNameLen == 0)
    {
        std::strcpy(outUtf8, Tr(TXT_PLAYER));
        fontMode = -1;                       // font of the current language
        return;
    }
    int visual[NAME_MAX_CHARS + 2];
    int n = BuildVisualName(gNameCp, gNameLen, visual);
    EncodeUtf8(visual, n, outUtf8);
    fontMode = NameHasPersian() ? 1 : 0;
}

void DrawNameText(int x, int y, int size, Color color, int maxWidth)
{
    char text[128];
    int fontMode;
    GetNameDisplay(text, fontMode);
    while (size > 12 && MeasureTextClean(text, size, fontMode) > maxWidth) size--;
    DrawTextClean(text, x, y, size, color, fontMode);
}

void SaveProfile()
{
    char buf[128];
    EncodeUtf8(gNameCp, gNameLen, buf);
    SaveFileText("profile.cfg", buf);
}

// Permanent ability upgrades and unspent Level Up points are stored separately
// so they are not lost when the player starts a new run or returns to a checkpoint.
void SavePlayerUpgrades(int hpUpgradeCount, int damageUpgradeCount, int levelUpPoints)
{
    char data[128];
    std::snprintf(data, sizeof(data), "%d %d %d",
                  hpUpgradeCount, damageUpgradeCount, levelUpPoints);
    SaveFileText("player_upgrades.cfg", data);
}

void LoadPlayerUpgrades(int& hpUpgradeCount, int& damageUpgradeCount, int& levelUpPoints)
{
    if (!FileExists("player_upgrades.cfg")) return;

    char* data = LoadFileText("player_upgrades.cfg");
    if (data == nullptr) return;

    int loadedHP = 0;
    int loadedDamage = 0;
    int loadedPoints = 0;
    if (std::sscanf(data, "%d %d %d", &loadedHP, &loadedDamage, &loadedPoints) == 3)
    {
        // Keep values non-negative and avoid integer overflow from a damaged config file.
        if (loadedHP < 0) loadedHP = 0;
        if (loadedDamage < 0) loadedDamage = 0;
        if (loadedPoints < 0) loadedPoints = 0;
        if (loadedHP > 100000) loadedHP = 100000;
        if (loadedDamage > 100000) loadedDamage = 100000;
        if (loadedPoints > 100000000) loadedPoints = 100000000;

        hpUpgradeCount = loadedHP;
        damageUpgradeCount = loadedDamage;
        levelUpPoints = loadedPoints;
    }

    UnloadFileText(data);
}

// Elemental snakes (Fire / Ice / Poison) are unlocked once, with Level Up points, and stay unlocked.
const int ELEMENT_SNAKE_COUNT = 3;
const int ELEMENT_UNLOCK_COST = 500;        // Level Up points needed to unlock one elemental snake
enum ElementId { ELEMENT_FIRE = 0, ELEMENT_ICE = 1, ELEMENT_POISON = 2 };
bool  gElementUnlocked[ELEMENT_SNAKE_COUNT] = { false, false, false };
float gElementFlash[ELEMENT_SNAKE_COUNT] = { 0.0f, 0.0f, 0.0f };      // white flash right after unlocking

void SaveElementUnlocks()
{
    char data[64];
    std::snprintf(data, sizeof(data), "%d %d %d",
                  gElementUnlocked[0] ? 1 : 0, gElementUnlocked[1] ? 1 : 0, gElementUnlocked[2] ? 1 : 0);
    SaveFileText("element_snakes.cfg", data);
}

void LoadElementUnlocks()
{
    if (!FileExists("element_snakes.cfg")) return;
    char* data = LoadFileText("element_snakes.cfg");
    if (data == nullptr) return;
    int a = 0, b = 0, c = 0;
    if (std::sscanf(data, "%d %d %d", &a, &b, &c) == 3)
    {
        gElementUnlocked[0] = (a == 1);
        gElementUnlocked[1] = (b == 1);
        gElementUnlocked[2] = (c == 1);
    }
    UnloadFileText(data);
}

// Spends the Level Up points and unlocks the snake. Returns true when it was unlocked now.
bool TryUnlockElement(int index, int& levelUpPoints)
{
    if (index < 0 || index >= ELEMENT_SNAKE_COUNT) return false;
    if (gElementUnlocked[index]) return false;
    if (levelUpPoints < ELEMENT_UNLOCK_COST) return false;
    levelUpPoints -= ELEMENT_UNLOCK_COST;
    gElementUnlocked[index] = true;
    gElementFlash[index] = 1.0f;
    return true;
}

// Makes the corners of a square RGBA image transparent (round photo)
void MakeCircleAlpha(Color* px, int size)
{
    float c = (size - 1) * 0.5f;
    float radius = size * 0.5f;
    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            float dx = x - c;
            float dy = y - c;
            float r = std::sqrt(dx * dx + dy * dy);
            float a = (radius - r) / 1.5f;
            if (a < 0.0f) a = 0.0f;
            if (a > 1.0f) a = 1.0f;
            px[y * size + x].a = (unsigned char)(px[y * size + x].a * a);
        }
    }
}

void SetAvatarFromImage(Image& img)
{
    if (gAvatarLoaded) UnloadTexture(gAvatarTex);
    gAvatarTex = LoadTextureFromImage(img);
    GenTextureMipmaps(&gAvatarTex);
    SetTextureFilter(gAvatarTex, TEXTURE_FILTER_TRILINEAR);
    gAvatarLoaded = (gAvatarTex.id != 0);
}

// Photo dropped on the window: crop to a square, 128x128, round, save.
bool LoadAvatarFromFile(const char* path)
{
    Image img = LoadImage(path);
    if (img.data == nullptr) return false;
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int side = (img.width < img.height) ? img.width : img.height;
    ImageCrop(&img, Rectangle{ (float)((img.width - side) / 2), (float)((img.height - side) / 2), (float)side, (float)side });
    ImageResize(&img, 128, 128);
    MakeCircleAlpha((Color*)img.data, 128);
    ExportImage(img, "profile_avatar.png");
    SetAvatarFromImage(img);
    UnloadImage(img);
    return gAvatarLoaded;
}

void LoadProfile()
{
    if (FileExists("profile.cfg"))
    {
        char* t = LoadFileText("profile.cfg");
        if (t != nullptr)
        {
            int cps[128];
            int n = DecodeUtf8(t, cps, 128);
            gNameLen = 0;
            for (int i = 0; i < n && gNameLen < NAME_MAX_CHARS; i++)
            {
                int c = NormalizeNameChar(cps[i]);
                if (c != 0) gNameCp[gNameLen++] = c;
            }
            UnloadFileText(t);
        }
    }
    if (FileExists("profile_avatar.png"))
    {
        Image img = LoadImage("profile_avatar.png");
        if (img.data != nullptr)
        {
            SetAvatarFromImage(img);
            UnloadImage(img);
        }
    }
}

bool IsImageFile(const char* path)
{
    const char* dot = std::strrchr(path, '.');
    if (dot == nullptr) return false;
    char ext[8];
    int i = 0;
    for (; dot[i] && i < 7; i++) ext[i] = (char)((dot[i] >= 'A' && dot[i] <= 'Z') ? dot[i] + 32 : dot[i]);
    ext[i] = '\0';
    return std::strcmp(ext, ".png") == 0 || std::strcmp(ext, ".jpg") == 0 || std::strcmp(ext, ".jpeg") == 0 ||
           std::strcmp(ext, ".bmp") == 0 || std::strcmp(ext, ".tga") == 0;
}

void UpdateNameInput()
{
    static float holdTimer = 0.0f;
    bool changed = false;

    int ch = GetCharPressed();
    while (ch > 0)
    {
        int cp = NormalizeNameChar(ch);
        if (cp != 0 && gNameLen < NAME_MAX_CHARS)
        {
            gNameCp[gNameLen++] = cp;
            changed = true;
        }
        ch = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE))
    {
        if (gNameLen > 0) { gNameLen--; changed = true; }
        holdTimer = 0.0f;
    }
    else if (IsKeyDown(KEY_BACKSPACE))
    {
        holdTimer += GetFrameTime();
        if (holdTimer > 0.45f)
        {
            if (gNameLen > 0) { gNameLen--; changed = true; }
            holdTimer = 0.40f;                  // repeat while the key is held
        }
    }
    else holdTimer = 0.0f;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) gNameFocus = false;
    if (changed) SaveProfile();
}

void DrawAvatar(Vector2 center, float radius)
{
    DrawCircleV(center, radius + 3.0f, Color{ 170, 245, 70, 255 });     // lime ring
    DrawCircleV(center, radius + 1.0f, Color{ 12, 20, 14, 255 });
    if (gAvatarLoaded)
    {
        Rectangle src = { 0, 0, (float)gAvatarTex.width, (float)gAvatarTex.height };
        Rectangle dst = { center.x, center.y, radius * 2.0f, radius * 2.0f };
        DrawTexturePro(gAvatarTex, src, dst, Vector2{ radius, radius }, 0.0f, WHITE);
    }
    else
    {
        Color sil = { 90, 130, 90, 255 };                               // empty-photo silhouette
        DrawCircleV(Vector2{ center.x, center.y - radius * 0.22f }, radius * 0.30f, sil);
        DrawEllipse((int)center.x, (int)(center.y + radius * 0.62f), radius * 0.55f, radius * 0.38f, sil);
    }
}

void DrawNameBox(Rectangle box, bool focused)
{
    Color lime = { 190, 255, 90, 255 };
    DrawRectangleRec(box, Color{ 10, 14, 12, 235 });
    DrawRectangleLinesEx(box, focused ? 3.0f : 2.0f, focused ? lime : Color{ 90, 140, 70, 255 });

    const int pad = 12;
    int size = 26;
    int textW = 0;
    bool rtl = false;
    bool blink = focused && (((int)(GetTime() * 2.0)) % 2 == 0);

    if (gNameLen == 0)
    {
        const char* hint = Tr(TXT_NAME_HINT);
        int hw = MeasureTextClean(hint, 20);
        rtl = (gLang == LANG_FA);
        int x = rtl ? (int)(box.x + box.width - pad - hw) : (int)(box.x + pad);
        DrawTextClean(hint, x, (int)(box.y + box.height / 2 - 11), 20, Color{ 120, 120, 120, 255 });
        textW = 0;
        if (blink)
        {
            int cx = rtl ? (int)(box.x + box.width - pad) : (int)(box.x + pad);
            DrawRectangle(cx, (int)(box.y + 9), 2, (int)box.height - 18, lime);
        }
        return;
    }

    char text[128];
    int fontMode;
    GetNameDisplay(text, fontMode);
    rtl = (fontMode == 1);
    int maxW = (int)box.width - 2 * pad - 6;
    while (size > 14 && MeasureTextClean(text, size, fontMode) > maxW) size--;
    textW = MeasureTextClean(text, size, fontMode);
    int x = rtl ? (int)(box.x + box.width - pad - textW) : (int)(box.x + pad);
    DrawTextClean(text, x, (int)(box.y + box.height / 2 - size / 2 - 2), size, RAYWHITE, fontMode);

    if (blink)
    {
        int cx = rtl ? x - 3 : x + textW + 3;       // new letters appear at the left in Persian
        DrawRectangle(cx, (int)(box.y + 9), 2, (int)box.height - 18, lime);
    }
}


const Rectangle FRAME_PANEL={120,131,600,167};
const int FOOD_BONUS=2;
const int BASE_EXP_REQUIRED=150;
int lastDx=1,lastDy=0;   // direction used by the last real move
struct Snake
{
    int x[MAX_SNAKE];
    int y[MAX_SNAKE];
    int length;
    int dx;
    int dy;
};

Snake gPrevSnake;          // snake before the last move (for smooth gliding)
float gMoveT = 1.0f;       // progress of the current step, 0..1

struct Food
{
    int x;
    int y;
    int expValue;
    int type;
};

enum GameState
{
    MENU,
    ABILITY,
    SETTINGS,
    PLAYING,
    GAME_OVER,
    VICTORIA,
    PROFILE
};

// ------------------------------------------------------------
// Utility
// ------------------------------------------------------------
Color MakeColor(unsigned char r, unsigned char g, unsigned char b)
{
    return Color{ r, g, b, 255 };
}

// Brighten or darken a color without changing its alpha channel.
Color ChangeBrightness(Color color, float factor)
{
    float r = color.r * factor;
    float g = color.g * factor;
    float b = color.b * factor;

    if (r < 0.0f) r = 0.0f;
    if (r > 255.0f) r = 255.0f;
    if (g < 0.0f) g = 0.0f;
    if (g > 255.0f) g = 255.0f;
    if (b < 0.0f) b = 0.0f;
    if (b > 255.0f) b = 255.0f;

    return Color{
        (unsigned char)r,
        (unsigned char)g,
        (unsigned char)b,
        color.a
    };
}

// Draw one pixel-like snake segment. The same function is used by the
// real snake and the animated settings preview, so their appearance matches.
void DrawSnakePixel(int x, int y, int size, Color baseColor,
                    bool isHead, int dx, int dy)
{
    if (size < 6) return;

    Color shadowColor = ChangeBrightness(baseColor, 0.58f);
    Color highlightColor = ChangeBrightness(baseColor, 1.30f);

    // Small dark offset gives each segment a distinct pixel edge.
    DrawRectangle(x + 2, y + 3, size - 2, size - 2, shadowColor);

    // Main colored pixel.
    DrawRectangle(x + 1, y + 1, size - 2, size - 2, baseColor);

    // Bright upper-left highlight.
    int highlightWidth = size - 8;
    int highlightHeight = size >= 24 ? 4 : 3;
    if (highlightWidth > 0)
    {
        DrawRectangle(x + 3, y + 3,
                      highlightWidth, highlightHeight,
                      highlightColor);
    }

    // Add two eyes to the head and orient them toward the movement direction.
    if (isHead)
    {
        if (dx == 0 && dy == 0) dx = 1;

        int eyeSize = size / 7;
        if (eyeSize < 2) eyeSize = 2;

        int eye1X = x;
        int eye1Y = y;
        int eye2X = x;
        int eye2Y = y;

        if (dx > 0)
        {
            eye1X = x + size - 3 * eyeSize;
            eye2X = eye1X;
            eye1Y = y + 4;
            eye2Y = y + size - eyeSize - 4;
        }
        else if (dx < 0)
        {
            eye1X = x + eyeSize;
            eye2X = eye1X;
            eye1Y = y + 4;
            eye2Y = y + size - eyeSize - 4;
        }
        else if (dy > 0)
        {
            eye1Y = y + size - 3 * eyeSize;
            eye2Y = eye1Y;
            eye1X = x + 4;
            eye2X = x + size - eyeSize - 4;
        }
        else
        {
            eye1Y = y + eyeSize;
            eye2Y = eye1Y;
            eye1X = x + 4;
            eye2X = x + size - eyeSize - 4;
        }

        DrawRectangle(eye1X, eye1Y, eyeSize, eyeSize, RAYWHITE);
        DrawRectangle(eye2X, eye2Y, eyeSize, eyeSize, RAYWHITE);

        int pupilSize = eyeSize / 2;
        if (pupilSize < 1) pupilSize = 1;
        Color pupilColor = MakeColor(20, 30, 45);
        DrawRectangle(eye1X + eyeSize / 4, eye1Y + eyeSize / 4,
                      pupilSize, pupilSize, pupilColor);
        DrawRectangle(eye2X + eyeSize / 4, eye2Y + eyeSize / 4,
                      pupilSize, pupilSize, pupilColor);
    }
}

bool PointInsideRect(int x, int y, Rectangle rect)
{
    return CheckCollisionPointRec(Vector2{ (float)x, (float)y }, rect);
}

bool SnakeContains(const Snake& snake, int x, int y)
{
    for (int i = 0; i < snake.length; i++)
    {
        if (snake.x[i] == x && snake.y[i] == y)
            return true;
    }

    return false;
}

// ------------------------------------------------------------
// Food
// ------------------------------------------------------------
int GetFoodValue(int baseValue,int level){
    int steps=(level-1)/10;
    double v=baseValue*FOOD_BONUS*std::pow(1.5,steps);
    return(int)(std::round(v/5.0)*5);}
int GetExpRequired(int level)
{
    int steps=(level-1)/10;
    double v=BASE_EXP_REQUIRED*std::pow(1.5,steps);
    return (int)(std::round(v/5.0)*5);
}
void CreateFood(Food& food, const Snake& snake, int level)
{
    do
    {
        food.x = GetRandomValue(0, BOARD_COLS - 1);
        food.y = GetRandomValue(0, BOARD_ROWS - 1);
    }
    while (SnakeContains(snake, food.x, food.y));

    int randomFood = GetRandomValue(1,100);

    // 0 -> normal food, 1 -> special food
    if(randomFood<=70){
            food.type=0;food.expValue=GetFoodValue(10,level);}
    else if(randomFood<=95){
            food.type=1;food.expValue=GetFoodValue(50,level);}
    else{
            food.type=2;food.expValue=GetFoodValue(100,level);}
}

// ------------------------------------------------------------
// Snake / Game reset
// ------------------------------------------------------------
void ResetSnake(Snake& snake)
{
    snake.length = 3;
    snake.x[0] = BOARD_COLS / 2;
    snake.y[0] = BOARD_ROWS / 2;
    snake.x[1] = snake.x[0] - 1;
    snake.y[1] = snake.y[0];
    snake.x[2] = snake.x[0] - 2;
    snake.y[2] = snake.y[0];

    snake.dx = 1;
    snake.dy = 0;
    lastDx = 1;
    lastDy = 0;
}

void ResetEnemies();   // defined with the enemy code below
void ResetGame(Snake& snake, Food& food, int& level, int& exp, int& score, float& moveTimer, int& hp, int maxHP)
{
    level = 1;
    exp = 0;
    hp = maxHP;
    ResetEnemies();

    expRequired=GetExpRequired(1);
    score = 0;
    moveTimer = 0.0f;

    ResetSnake(snake);
    gPrevSnake = snake;
    CreateFood(food, snake, level);
}

// ------------------------------------------------------------
// Input
// ------------------------------------------------------------
void ReadDirectionInput(Snake& snake)
{
    if (IsKeyPressed(KEY_UP) && lastDy != 1)
    {
        snake.dx = 0;
        snake.dy = -1;
    }
    else if (IsKeyPressed(KEY_DOWN) && lastDy != -1)
    {
        snake.dx = 0;
        snake.dy = 1;
    }
    else if (IsKeyPressed(KEY_LEFT) && lastDx != 1)
    {
        snake.dx = -1;
        snake.dy = 0;
    }
    else if (IsKeyPressed(KEY_RIGHT) && lastDx != -1)
    {
        snake.dx = 1;
        snake.dy = 0;
    }
}

// ------------------------------------------------------------
// Movement and collision
// ------------------------------------------------------------
void MoveSnake(Snake& snake, int level, bool& gameOver)
{
    int newX = snake.x[0] + snake.dx;
    int newY = snake.y[0] + snake.dy;

    // Level 1-49: all outer walls closed.
    // Level 50-69: top/bottom open.
    // Level 70+: left/right also open.
    if (level >= 70)
    {
        if (newX < 0) newX = BOARD_COLS - 1;
        if (newX >= BOARD_COLS) newX = 0;
        if (newY < 0) newY = BOARD_ROWS - 1;
        if (newY >= BOARD_ROWS) newY = 0;
    }
    else if (level >= 50)
    {
        // Horizontal borders are open.
        if (newY < 0) newY = BOARD_ROWS - 1;
        if (newY >= BOARD_ROWS) newY = 0;

        // Vertical borders remain walls.
        if (newX < 0 || newX >= BOARD_COLS)
        {
            gameOver = true;
            return;
        }
    }
    else
    {
        if (newX < 0 || newX >= BOARD_COLS || newY < 0 || newY >= BOARD_ROWS)
        {
            gameOver = true;
            return;
        }
    }

    // Body collision.
    for (int i = 0; i < snake.length - 1; i++)
    {
        if (snake.x[i] == newX && snake.y[i] == newY)
        {
            gameOver = true;
            return;
        }
    }

    // Shift body.
    for (int i = snake.length - 1; i > 0; i--)
    {
        snake.x[i] = snake.x[i - 1];
        snake.y[i] = snake.y[i - 1];
    }

    snake.x[0] = newX;
    snake.y[0] = newY;
    lastDx = snake.dx;
    lastDy = snake.dy;
}

void GrowSnake(Snake& snake)
{
    if (snake.length < MAX_SNAKE)
    {
        snake.x[snake.length] = snake.x[snake.length - 1];
        snake.y[snake.length] = snake.y[snake.length - 1];
        snake.length++;
    }
}

// ------------------------------------------------------------
// UI
// ------------------------------------------------------------
bool ButtonHit(Rectangle rect)
{
    return CheckCollisionPointRec(GetUIMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void DrawButton(const char* text, Rectangle rect, int fontMode=-1)
{
    float sx=rect.width/FRAME_PANEL.width;
    float sy=rect.height/FRAME_PANEL.height;
    Rectangle src={0,0,(float)gButtonFrame.width,(float)gButtonFrame.height};
    Rectangle dest={rect.x-FRAME_PANEL.x*sx,
                    rect.y-FRAME_PANEL.y*sy,
                    gButtonFrame.width*sx,
                    gButtonFrame.height*sy};
    bool hover = CheckCollisionPointRec(GetUIMousePosition(),rect);

    Color tint= hover ?WHITE:Color{205,205,205,255};
    DrawTexturePro(gButtonFrame,src,dest,Vector2{0,0},0.0f,tint);
    int fontSize =(int)(rect.height*0.55f);
    int tw= MeasureTextClean(text, fontSize, fontMode);
    while(tw>rect.width*0.72f&&fontSize>12){
            fontSize--;
            tw=MeasureTextClean(text,fontSize,fontMode);}
    DrawTextClean(text,
             (int)(rect.x + rect.width / 2 -tw / 2),
             (int)(rect.y + rect.height / 2 - fontSize / 2),
             fontSize,
             hover?WHITE:Color{190,255,90,255},fontMode);

}

void DrawColorChoice(const char* name, Color color, Rectangle rect, Color currentColor)
{
    bool selected = (color.r == currentColor.r &&
                     color.g == currentColor.g &&
                     color.b == currentColor.b);

    DrawRectangleRec(rect, color);
    DrawRectangleLinesEx(rect, selected ? 4 : 2, selected ? RAYWHITE : DARKGRAY);
    DrawTextClean(name, (int)rect.x, (int)rect.y + (int)rect.height + 5, 16, RAYWHITE);
}

bool ColorButton(const char* name, Color color, Rectangle rect, Color& target, bool showSelected=true)
{
    bool clicked = CheckCollisionPointRec(GetUIMousePosition(), rect) &&
                   IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    bool selected = showSelected && (color.r == target.r && color.g == target.g && color.b == target.b);
    DrawRectangleRec(rect, color);
    DrawRectangleLinesEx(rect, selected ? 4 : 2, selected ? RAYWHITE : GRAY);
    DrawTextClean(name, (int)rect.x, (int)rect.y + (int)rect.height + 5, 16, RAYWHITE);

    if (clicked)
        target = color;

    return clicked;
}

// ------------------------------------------------------------
// Drawing game
// ------------------------------------------------------------
// ------------------------------------------------------------
// Enemy snakes (from level 11) and boss snakes (from level 20)
//   - enemies enter through the walls and shoot arrows at you
//   - ENEMY LEVEL = your level - 1 (level 11 -> enemies of level 10, then +1 for every level you gain);
//     their HP and damage grow with their level
//   - BOSS snakes come when you reach level 20, 30, 40 ... and have YOUR level
//   - you shoot back with S; a killed snake disappears and drops food
//     (the same 10 / 50 / 100 foods) where its body was
//   - from level 11 no food appears at random any more: enemies are the food source
// Change the numbers below to tune the game.
// ------------------------------------------------------------
const int   ENEMY_START_LEVEL = 11;         // enemy snakes appear from this player level
const int   ENEMY_LEVEL = 10;               // enemy level when you are at level 11
const int   ENEMY_HP_PER_LEVEL = 10;        // enemy HP = enemy level x 10
const int   ENEMY_ARROW_DAMAGE = 10;        // arrow damage of a level 10 enemy
const int   ENEMY_DAMAGE_LEVELS = 5;        // +1 arrow damage every 5 enemy levels
const int   ENEMY_TOUCH_FACTOR = 2;         // running into an enemy = 2 x its arrow damage
const int   ENEMY_TOUCH_MAX = 60;
const int   ENEMY_TARGET_LENGTH = 6;
const float ENEMY_STEP_TIME = 0.30f;        // seconds per cell
const float ENEMY_SHOOT_MIN = 1.8f;         // seconds between two arrows
const float ENEMY_SHOOT_MAX = 3.0f;
const float ENEMY_TOUCH_COOLDOWN = 0.8f;
const int   ENEMY_KILL_HEAL = 15;           // HP you get back for every kill

const int   BOSS_START_LEVEL = 20;          // first boss comes when you reach this level
const int   BOSS_EVERY = 10;                // then one more boss every 10 levels
const int   BOSS_LENGTH = 14;
const float BOSS_STEP_TIME = 0.38f;
const float BOSS_SHOOT_MIN = 2.2f;
const float BOSS_SHOOT_MAX = 3.2f;
const int   BOSS_HP_PER_LEVEL = 30;         // boss HP = your level x 30
const int   BOSS_ARROW_DAMAGE = 20;         // damage of each of its 3 arrows at level 20
const int   BOSS_DAMAGE_LEVELS = 3;         // +1 arrow damage every 3 levels
const int   BOSS_TOUCH_DAMAGE = 40;
const int   BOSS_TOUCH_MAX = 70;
const int   BOSS_KILL_HEAL = 50;

const int   PLAYER_ARROW_DAMAGE =1;       // your arrow damage at level 11 (4 arrows kill a level 10 enemy)
const int   PLAYER_DAMAGE_PER_LEVEL = 2;    // +2 damage for every level above 11
const float PLAYER_SHOOT_COOLDOWN = 0.45f;
const float ARROW_SPEED = 14.0f;            // cells per second
const int   HEAL_ON_LEVEL_UP = 10;          // HP you get back for every new level
const int   MAX_ENEMIES = 5;                // enemies + boss at the same time
const int   MAX_ENEMY_LENGTH = BOSS_LENGTH;
const int   MAX_ARROWS = 64;
const int   MAX_DROPS = 80;

struct Enemy
{
    bool alive;
    bool isBoss;
    int level;                  // enemy level (boss: the player level when it came)
    int maxHp, hp;
    int arrowDamage, touchDamage;
    int targetLength;
    float stepTime;
    int x[MAX_ENEMY_LENGTH + 1];
    int y[MAX_ENEMY_LENGTH + 1];
    int prevX[MAX_ENEMY_LENGTH + 1];   // cells before the last step (for gliding)
    int prevY[MAX_ENEMY_LENGTH + 1];
    int prevLength;
    int length;
    int dx, dy;                 // moving direction
    int inDx, inDy;             // direction into the board (from the wall it came through)
    int stepsInward;            // forced steps straight into the board after entering
    float stepTimer;
    float shootTimer;
    float hitFlash;
};

struct Arrow
{
    bool active;
    bool fromPlayer;
    float x, y;                 // center, in cell units
    int dx, dy;
    int damage;
};

Enemy gEnemies[MAX_ENEMIES];
Arrow gArrows[MAX_ARROWS];
Food  gDrops[MAX_DROPS];        // food dropped by killed snakes
int   gDropCount = 0;
float gEnemySpawnTimer = 0.0f;
float gPlayerShootTimer = 0.0f;
float gTouchCooldown = 0.0f;
float gEnemyBanner = 0.0f;      // "enemy snakes are coming" message time
const int MAX_BOSS_QUEUE = 16;
int   gBossQueueLevels[MAX_BOSS_QUEUE] = { 0 }; // preserve the level each queued boss belongs to
int   gBossQueue = 0;           // number of bosses waiting to enter
int   gBossAchievementMask = 0; // permanent earned-title bits
float gBossSpawnTimer = 0.0f;
float gBossBanner = 0.0f;       // "boss snake appears" message time
float gHurtFlash = 0.0f;        // red screen flash when the player is hurt
float gHurtPopupTimer = 0.0f;   // floating "-10" text
int   gHurtPopupValue = 0;
Vector2 gHurtPopupPos = { 0, 0 };
float gPlayerDamagePopupTimer=0.0f;   // floating "DAMAGE -25" text over the snake you hit
int gPlayerDamagePopupValue=0;
Vector2 gPlayerDamagePopupPos={0,0};

const int ENEMY_DIR_X[4] = { 1, -1, 0, 0 };
const int ENEMY_DIR_Y[4] = { 0, 0, 1, -1 };

// ---- levels, HP and damage -------------------------------------------------
int EnemyLevelFor(int playerLevel)               // you: 11 -> enemy 10, 12 -> 11, 13 -> 12 ...
{
    int l = playerLevel - 1;
    return (l < ENEMY_LEVEL) ? ENEMY_LEVEL : l;
}
int EnemyMaxHpFor(int enemyLevel)       { return enemyLevel * ENEMY_HP_PER_LEVEL; }
int EnemyArrowDamageFor(int enemyLevel) { return ENEMY_ARROW_DAMAGE + (enemyLevel - ENEMY_LEVEL) / ENEMY_DAMAGE_LEVELS; }
int EnemyTouchDamageFor(int enemyLevel)
{
    int d = EnemyArrowDamageFor(enemyLevel) * ENEMY_TOUCH_FACTOR;
    return (d > ENEMY_TOUCH_MAX) ? ENEMY_TOUCH_MAX : d;
}
int BossMaxHpFor(int bossLevel)         { return bossLevel * BOSS_HP_PER_LEVEL; }
int BossArrowDamageFor(int bossLevel)   { return BOSS_ARROW_DAMAGE + (bossLevel - BOSS_START_LEVEL) / BOSS_DAMAGE_LEVELS; }
int BossTouchDamageFor(int bossLevel)
{
    int d = BOSS_TOUCH_DAMAGE + (bossLevel - BOSS_START_LEVEL) / 2;
    return (d > BOSS_TOUCH_MAX) ? BOSS_TOUCH_MAX : d;
}
int GetPlayerArrowDamage(int playerLevel)
{
    int extra = playerLevel - ENEMY_START_LEVEL;
    if (extra < 0) extra = 0;
    return PLAYER_ARROW_DAMAGE + PLAYER_DAMAGE_PER_LEVEL * extra;
}

// Achievement bonuses stack additively: 20 + 40 + 60 + 80 = +200% maximum.
int GetBossAchievementBonusPercent()
{
    int bonus = 0;
    if (gBossAchievementMask & (1 << 0)) bonus += 20; // Snake Killer
    if (gBossAchievementMask & (1 << 1)) bonus += 40; // Viper Hunter
    if (gBossAchievementMask & (1 << 2)) bonus += 60; // Serpent Nightmare
    if (gBossAchievementMask & (1 << 3)) bonus += 80; // Dragon Slayer
    return bonus;
}

int ApplyBossAchievementDamageBonus(int damage)
{
    if (damage < 0) damage = 0;
    const int bonusPercent = GetBossAchievementBonusPercent();
    const long long scaled = (long long)damage * (100 + bonusPercent);
    return (int)((scaled + 50) / 100); // round to the nearest whole damage point
}

int GetPlayerArrowDamageWithBonuses(int playerLevel, int damageUpgradeCount)
{
    const int baseDamage =
        GetPlayerArrowDamage(playerLevel) + damageUpgradeCount * DAMAGE_UPGRADE_AMOUNT;
    return ApplyBossAchievementDamageBonus(baseDamage);
}

void SaveBossAchievements()
{
    char data[32];
    std::snprintf(data, sizeof(data), "%d", gBossAchievementMask);
    SaveFileText("boss_achievements.cfg", data);
}

void LoadBossAchievements()
{
    if (!FileExists("boss_achievements.cfg")) return;

    char* data = LoadFileText("boss_achievements.cfg");
    if (data == nullptr) return;

    int loadedMask = 0;
    if (std::sscanf(data, "%d", &loadedMask) == 1 && loadedMask >= 0)
        gBossAchievementMask = loadedMask & 0x0F;

    UnloadFileText(data);
}

void AwardBossAchievementForLevel(int bossLevel)
{
    int bit = 0;
    switch (bossLevel)
    {
        case 20: bit = (1 << 0); break;
        case 40: bit = (1 << 1); break;
        case 60: bit = (1 << 2); break;
        case 80: bit = (1 << 3); break;
        default: return; // bosses at levels 30, 50, 70, 90 do not grant these titles
    }

    if (gBossAchievementMask & bit) return; // every title and its bonus are awarded only once

    gBossAchievementMask |= bit;
    SaveBossAchievements();
    TraceLog(LOG_INFO, "Boss achievement unlocked at boss level %d!", bossLevel);
}

void ResetEnemies()
{
    for (int i = 0; i < MAX_ENEMIES; i++) gEnemies[i].alive = false;
    for (int i = 0; i < MAX_ARROWS; i++) gArrows[i].active = false;
    gDropCount = 0;
    gEnemySpawnTimer = 0.0f;
    gPlayerShootTimer = 0.0f;
    gTouchCooldown = 0.0f;
    gEnemyBanner = 0.0f;
    gBossQueue = 0;
    gBossSpawnTimer = 0.0f;
    gBossBanner = 0.0f;
    gHurtFlash = 0.0f;
    gHurtPopupTimer = 0.0f;
    gPlayerDamagePopupTimer = 0.0f;
}

// Called once when the player reaches level 11: the random food is removed and enemies start coming.
void OnEnemiesStart()
{
    gEnemySpawnTimer = 1.5f;
    gEnemyBanner = 3.5f;
}

// Called for every level the player reaches (20, 30, 40 ...): a boss will come.
void QueueBoss(int bossLevel)
{
    if (gBossQueue < MAX_BOSS_QUEUE)
        gBossQueueLevels[gBossQueue++] = bossLevel;

    if (gBossSpawnTimer <= 0.0f)
        gBossSpawnTimer = 2.5f;
}

bool ShouldRespawnMainFood(int level) { return level < ENEMY_START_LEVEL; }

// Prepare a fresh play session from the last saved checkpoint after Game Over.
// This resets the temporary world state, but leaves the four saved player stats unchanged.
void ResetWorldForCheckpointRestart(
    Snake& snake,
    Food& food,
    int level,
    int& exp,
    float& moveTimer
)
{
    // Reset progress within the current level.
    exp = 0;
    expRequired = GetExpRequired(level);

    // Reset movement and interpolation.
    moveTimer = 0.0f;
    gMoveT = 1.0f;

    // Clear all enemies, arrows, drops, queues and temporary combat effects.
    ResetEnemies();

    // Return the snake to its initial size and starting position.
    ResetSnake(snake);
    gPrevSnake = snake;

    // Remove any old food. Before enemy mode, create a fresh food item.
    food = Food{};
    if (ShouldRespawnMainFood(level))
    {
        CreateFood(food, snake, level);
    }
    else
    {
        // At level 11 and above, enemies provide the food drops.
        OnEnemiesStart();

        // Restart the boss for checkpoint levels 20, 30, 40, ...
        if (level >= BOSS_START_LEVEL && level < 100 && level % BOSS_EVERY == 0)
        {
            QueueBoss(level);
        }
    }
}

int MaxAliveEnemies(int level)
{
    int n = 2 + (level - ENEMY_START_LEVEL) / 15;
    if (n < 1) n = 1;
    if (n > 4) n = 4;
    return n;
}

int CountAliveEnemies()      // normal enemies only
{
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) if (gEnemies[i].alive && !gEnemies[i].isBoss) n++;
    return n;
}

int BossIndex()
{
    for (int i = 0; i < MAX_ENEMIES; i++) if (gEnemies[i].alive && gEnemies[i].isBoss) return i;
    return -1;
}

int EnemyIndexAt(int x, int y)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!gEnemies[i].alive) continue;
        for (int k = 0; k < gEnemies[i].length; k++)
            if (gEnemies[i].x[k] == x && gEnemies[i].y[k] == y) return i;
    }
    return -1;
}

bool EnemyOccupiesCell(int x, int y) { return EnemyIndexAt(x, y) >= 0; }

int EnemyTouchDamageAt(int x, int y)             // damage of the snake that stands in this cell
{
    int i = EnemyIndexAt(x, y);
    return (i >= 0) ? gEnemies[i].touchDamage : 0;
}

// Can an enemy step into this cell? (selfIndex: the walking enemy; its own tail is free when it is not growing)
bool EnemyCellFree(int x, int y, const Snake& player, int selfIndex, bool selfGrowing)
{
    if (x < 0 || x >= BOARD_COLS || y < 0 || y >= BOARD_ROWS) return false;
    if (SnakeContains(player, x, y)) return false;
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!gEnemies[i].alive) continue;
        int count = gEnemies[i].length;
        if (i == selfIndex && !selfGrowing) count--;       // the tail leaves this cell
        for (int k = 0; k < count; k++)
            if (gEnemies[i].x[k] == x && gEnemies[i].y[k] == y) return false;
    }
    return true;
}

float RandomRange(float a, float b) { return a + (b - a) * (GetRandomValue(0, 1000) / 1000.0f); }

// A snake enters through a wall: starts with one cell and grows to its full length.
void SpawnEnemy(const Snake& player, int playerLevel, bool boss, int bossLevelOverride = 0)
{
    int slot = -1;
    for (int i = 0; i < MAX_ENEMIES; i++) if (!gEnemies[i].alive) { slot = i; break; }
    if (slot < 0) return;

    for (int tries = 0; tries < 60; tries++)
    {
        int side = GetRandomValue(0, 3);
        int x, y, dx, dy;
        if (side == 0)      { x = 0;              y = GetRandomValue(2, BOARD_ROWS - 3); dx = 1;  dy = 0; }
        else if (side == 1) { x = BOARD_COLS - 1; y = GetRandomValue(2, BOARD_ROWS - 3); dx = -1; dy = 0; }
        else if (side == 2) { y = 0;              x = GetRandomValue(2, BOARD_COLS - 3); dx = 0;  dy = 1; }
        else                { y = BOARD_ROWS - 1; x = GetRandomValue(2, BOARD_COLS - 3); dx = 0;  dy = -1; }

        if (!EnemyCellFree(x, y, player, -1, true)) continue;
        if (std::abs(x - player.x[0]) + std::abs(y - player.y[0]) < 6) continue;   // not on top of the player

        Enemy& e = gEnemies[slot];
        e.alive = true;
        e.isBoss = boss;
        e.length = 1;
        e.x[0] = x;  e.y[0] = y;
        e.prevX[0] = x;  e.prevY[0] = y;  e.prevLength = 1;
        e.dx = dx;   e.dy = dy;
        e.inDx = dx; e.inDy = dy;
        e.hitFlash = 0.0f;
        e.stepTimer = ENEMY_STEP_TIME;
        if (boss)
        {
            e.level = (bossLevelOverride > 0) ? bossLevelOverride : playerLevel; // preserve the queued boss level
            e.maxHp = BossMaxHpFor(e.level);
            e.arrowDamage = BossArrowDamageFor(e.level);
            e.touchDamage = BossTouchDamageFor(e.level);
            e.targetLength = BOSS_LENGTH;
            e.stepTime = BOSS_STEP_TIME;
            e.stepsInward = GetRandomValue(5, 7);
            e.shootTimer = RandomRange(BOSS_SHOOT_MIN, BOSS_SHOOT_MAX);
        }
        else
        {
            e.level = EnemyLevelFor(playerLevel);                   // grows with your level
            e.maxHp = EnemyMaxHpFor(e.level);
            e.arrowDamage = EnemyArrowDamageFor(e.level);
            e.touchDamage = EnemyTouchDamageFor(e.level);
            e.targetLength = ENEMY_TARGET_LENGTH;
            e.stepTime = ENEMY_STEP_TIME;
            e.stepsInward = GetRandomValue(3, 5);
            e.shootTimer = RandomRange(ENEMY_SHOOT_MIN, ENEMY_SHOOT_MAX);
        }
        e.hp = e.maxHp;
        return;
    }
}

void StepEnemy(int idx, const Snake& player)
{
    Enemy& e = gEnemies[idx];
    bool growing = e.length < e.targetLength;
    int px = player.x[0], py = player.y[0];

    // remember where the body is now: the skin glides from here to the new cells
    e.prevLength = e.length;
    for (int k = 0; k < e.length; k++) { e.prevX[k] = e.x[k]; e.prevY[k] = e.y[k]; }

    int bestDir = -1;
    float bestScore = -1000.0f;
    for (int d = 0; d < 4; d++)
    {
        int nx = e.x[0] + ENEMY_DIR_X[d];
        int ny = e.y[0] + ENEMY_DIR_Y[d];
        if (e.length > 1 && ENEMY_DIR_X[d] == -e.dx && ENEMY_DIR_Y[d] == -e.dy) continue;   // no U-turn
        if (!EnemyCellFree(nx, ny, player, idx, growing)) continue;

        float score = GetRandomValue(0, 100) / 100.0f;
        if (ENEMY_DIR_X[d] == e.dx && ENEMY_DIR_Y[d] == e.dy) score += 1.5f;          // keep going straight
        if (e.stepsInward > 0)
            score += (ENEMY_DIR_X[d] == e.inDx && ENEMY_DIR_Y[d] == e.inDy) ? 6.0f : -6.0f;
        else
        {
            int dist = std::abs(nx - px) + std::abs(ny - py);
            score -= std::fabs((float)dist - 8.0f) * 0.12f;                           // stay about 8 cells away
            if ((nx == px || ny == py) && dist >= 3) score += 1.2f;                   // aligned: can shoot
            if (nx <= 1 || nx >= BOARD_COLS - 2 || ny <= 1 || ny >= BOARD_ROWS - 2) score -= 1.0f;   // do not hug the walls
        }
        if (score > bestScore) { bestScore = score; bestDir = d; }
    }
    if (bestDir < 0) return;                                                           // boxed in: wait

    if (growing) e.length++;
    for (int k = e.length - 1; k > 0; k--) { e.x[k] = e.x[k - 1]; e.y[k] = e.y[k - 1]; }
    e.dx = ENEMY_DIR_X[bestDir];
    e.dy = ENEMY_DIR_Y[bestDir];
    e.x[0] += e.dx;
    e.y[0] += e.dy;
    if (e.stepsInward > 0) e.stepsInward--;
}

void SpawnArrow(bool fromPlayer, float x, float y, int dx, int dy, int damage)
{
    for (int i = 0; i < MAX_ARROWS; i++)
    {
        if (gArrows[i].active) continue;
        gArrows[i].active = true;
        gArrows[i].fromPlayer = fromPlayer;
        gArrows[i].x = x;  gArrows[i].y = y;
        gArrows[i].dx = dx; gArrows[i].dy = dy;
        gArrows[i].damage = damage;
        return;
    }
}

void TryEnemyShoot(int idx, const Snake& player)
{
    Enemy& e = gEnemies[idx];
    int hx = e.x[0], hy = e.y[0];
    int dx = 0, dy = 0;
    int tol = e.isBoss ? 1 : 0;              // a boss shoots 3 arrows side by side, so it may be 1 cell off
    if (std::abs(hy - player.y[0]) <= tol && hx != player.x[0] && std::abs(player.x[0] - hx) <= 24)      dx = (player.x[0] > hx) ? 1 : -1;
    else if (std::abs(hx - player.x[0]) <= tol && hy != player.y[0] && std::abs(player.y[0] - hy) <= 24) dy = (player.y[0] > hy) ? 1 : -1;
    else return;                             // not in line with the player: keep waiting

    if (e.isBoss)
    {
        for (int lane = -1; lane <= 1; lane++)
        {
            float lx = hx + 0.5f + dx * 0.6f + (dx == 0 ? (float)lane : 0.0f);
            float ly = hy + 0.5f + dy * 0.6f + (dy == 0 ? (float)lane : 0.0f);
            SpawnArrow(false, lx, ly, dx, dy, e.arrowDamage);
        }
        e.shootTimer = RandomRange(BOSS_SHOOT_MIN, BOSS_SHOOT_MAX);
    }
    else
    {
        SpawnArrow(false, hx + 0.5f + dx * 0.6f, hy + 0.5f + dy * 0.6f, dx, dy, e.arrowDamage);
        e.shootTimer = RandomRange(ENEMY_SHOOT_MIN, ENEMY_SHOOT_MAX);
    }
}

// The player shoots along the direction he is moving. Returns true when an arrow was fired.
bool FirePlayerArrow(const Snake& snake, int playerDamage)
{
    if (gPlayerShootTimer > 0.0f) return false;

    SpawnArrow(
        true,
        snake.x[0] + 0.5f + snake.dx * 0.6f,
        snake.y[0] + 0.5f + snake.dy * 0.6f,
        snake.dx,
        snake.dy,
        playerDamage
    );

    gPlayerShootTimer = PLAYER_SHOOT_COOLDOWN;
    return true;
}

void HurtPlayer(int& hp, int amount, Vector2 popupPos)
{
    hp -= amount;
    if (hp < 0) hp = 0;
    gHurtFlash = 1.0f;
    gHurtPopupTimer = 1.0f;
    gHurtPopupValue = amount;
    gHurtPopupPos = popupPos;
}

void AddDrop(int x, int y, int level, const Snake& player, int forceType)
{
    if (gDropCount >= MAX_DROPS) return;
    if (SnakeContains(player, x, y)) return;
    for (int i = 0; i < gDropCount; i++) if (gDrops[i].x == x && gDrops[i].y == y) return;

    Food& f = gDrops[gDropCount++];
    f.x = x;  f.y = y;
    int roll = GetRandomValue(1, 100);              // same chances as the normal food
    int type = (roll <= 70) ? 0 : (roll <= 95) ? 1 : 2;
    if (forceType >= 0) type = forceType;
    f.type = type;
    f.expValue = GetFoodValue(type == 0 ? 10 : (type == 1 ? 50 : 100), level);
}

// The snake dies: its body disappears and food takes its place (every second body cell;
// the head of a boss always drops the biggest food).
void KillEnemy(int idx, int level, const Snake& player, int& hp, int maxHP)
{
    Enemy& e = gEnemies[idx];
    for (int k = 0; k < e.length; k += 2)
        AddDrop(e.x[k], e.y[k], level, player, (e.isBoss && k == 0) ? 2 : -1);
    int heal = e.isBoss ? BOSS_KILL_HEAL : ENEMY_KILL_HEAL;
    bool wasBoss = e.isBoss;
    const int defeatedLevel = e.level;
    e.alive = false;
    hp += heal;
    if (hp > maxHP) hp = maxHP;

    if (wasBoss)
        AwardBossAchievementForLevel(defeatedLevel);

    if (!wasBoss && gEnemySpawnTimer > 3.0f) gEnemySpawnTimer = 3.0f;      // the next enemy comes soon
}

void UpdateArrows(float dt, const Snake& player, int level, int& hp, int maxHP)
{
    for (int i = 0; i < MAX_ARROWS; i++)
    {
        Arrow& a = gArrows[i];
        if (!a.active) continue;

        float remaining = ARROW_SPEED * dt;
        while (remaining > 0.0f && a.active)
        {
            float step = (remaining < 0.4f) ? remaining : 0.4f;      // small steps: no tunneling
            a.x += a.dx * step;
            a.y += a.dy * step;
            remaining -= step;

            int cx = (int)std::floor(a.x);
            int cy = (int)std::floor(a.y);
            if (cx < 0 || cx >= BOARD_COLS || cy < 0 || cy >= BOARD_ROWS) { a.active = false; break; }

            if (a.fromPlayer)
            {
                int ei = EnemyIndexAt(cx, cy);
                if (ei >= 0)
                {
                    int damageDealt = a.damage;
                    if (damageDealt > gEnemies[ei].hp) damageDealt = gEnemies[ei].hp;
                    gEnemies[ei].hp -= damageDealt;
                    gEnemies[ei].hitFlash = 0.15f;
                    gPlayerDamagePopupTimer = 1.0f;
                    gPlayerDamagePopupValue = damageDealt;
                    gPlayerDamagePopupPos = Vector2{ (float)(BOARD_X + cx * CELL_SIZE + CELL_SIZE / 2), (float)(BOARD_Y + cy * CELL_SIZE) };
                    a.active = false;
                    if (gEnemies[ei].hp <= 0) KillEnemy(ei, level, player, hp, maxHP);
                }
            }
            else if (SnakeContains(player, cx, cy))
            {
                Vector2 pos = { (float)(BOARD_X + player.x[0] * CELL_SIZE), (float)(BOARD_Y + player.y[0] * CELL_SIZE) };
                HurtPlayer(hp, a.damage, pos);
                a.active = false;
            }
        }
    }
}

// Everything that belongs to the enemy system, once per frame while playing.
void UpdateEnemySystem(float dt, const Snake& player, int level, int& hp, int maxHP)
{
    gPlayerShootTimer -= dt;  if (gPlayerShootTimer < 0.0f) gPlayerShootTimer = 0.0f;
    gTouchCooldown -= dt;     if (gTouchCooldown < 0.0f) gTouchCooldown = 0.0f;
    gHurtFlash -= dt * 2.5f;  if (gHurtFlash < 0.0f) gHurtFlash = 0.0f;
    gHurtPopupTimer -= dt * 1.2f; if (gHurtPopupTimer < 0.0f) gHurtPopupTimer = 0.0f;
    gPlayerDamagePopupTimer -= dt * 1.2f; if (gPlayerDamagePopupTimer < 0.0f) gPlayerDamagePopupTimer = 0.0f;
    gEnemyBanner -= dt;       if (gEnemyBanner < 0.0f) gEnemyBanner = 0.0f;
    gBossBanner -= dt;        if (gBossBanner < 0.0f) gBossBanner = 0.0f;
    if (level < ENEMY_START_LEVEL) return;

    gEnemySpawnTimer -= dt;
    if (gEnemySpawnTimer <= 0.0f && CountAliveEnemies() < MaxAliveEnemies(level))
    {
        SpawnEnemy(player, level, false);
        gEnemySpawnTimer = 7.0f;
    }

    // a boss enters when one is waiting and there is no other boss on the board
    if (gBossQueue > 0)
    {
        gBossSpawnTimer -= dt;
        if (gBossSpawnTimer <= 0.0f && BossIndex() < 0)
        {
            const int queuedBossLevel = gBossQueueLevels[0];
            SpawnEnemy(player, level, true, queuedBossLevel);
            if (BossIndex() >= 0)
            {
                for (int q = 1; q < gBossQueue; q++)
                    gBossQueueLevels[q - 1] = gBossQueueLevels[q];

                gBossQueue--;
                gBossBanner = 4.0f;
                gBossSpawnTimer = (gBossQueue > 0) ? 2.5f : 0.0f;
            }
            else gBossSpawnTimer = 1.0f;          // no free place yet: try again soon
        }
    }

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        Enemy& e = gEnemies[i];
        if (!e.alive) continue;
        e.hitFlash -= dt;  if (e.hitFlash < 0.0f) e.hitFlash = 0.0f;

        e.stepTimer -= dt;
        if (e.stepTimer <= 0.0f)
        {
            e.stepTimer += e.stepTime;
            StepEnemy(i, player);
        }

        e.shootTimer -= dt;
        if (e.shootTimer <= 0.0f) TryEnemyShoot(i, player);
    }

    UpdateArrows(dt, player, level, hp, maxHP);
}

// What the head of the player finds at its cell: a drop of a snake or the normal food.
// Returns the EXP value (0 = nothing). mainFood = true when it was the normal food.
int CollectFoodAt(const Snake& snake, Food& food, bool& mainFood)
{
    mainFood = false;
    int x = snake.x[0], y = snake.y[0];
    if (food.expValue > 0 && food.x == x && food.y == y)
    {
        mainFood = true;
        return food.expValue;
    }
    for (int i = 0; i < gDropCount; i++)
    {
        if (gDrops[i].x == x && gDrops[i].y == y)
        {
            int value = gDrops[i].expValue;
            gDrops[i] = gDrops[gDropCount - 1];
            gDropCount--;
            return value;
        }
    }
    return 0;
}

void DrawOuterWalls(int level)
{
    Color wallColor = MakeColor(180, 180, 180);
    int thickness = 6;

    // Vertical walls are closed until level 70.
    if (level < 70)
    {
        DrawRectangle(BOARD_X - thickness, BOARD_Y, thickness, BOARD_HEIGHT, wallColor);
        DrawRectangle(BOARD_X + BOARD_WIDTH, BOARD_Y, thickness, BOARD_HEIGHT, wallColor);
    }

    // Horizontal walls are closed until level 50.
    if (level < 50)
    {
        DrawRectangle(BOARD_X, BOARD_Y - thickness, BOARD_WIDTH, thickness, wallColor);
        DrawRectangle(BOARD_X, BOARD_Y + BOARD_HEIGHT, BOARD_WIDTH, thickness, wallColor);
    }
}

void DrawFood(const Food& food, Color foodColor)
{
    const int px = BOARD_X + food.x * CELL_SIZE;
    const int py = BOARD_Y + food.y * CELL_SIZE;

    const Vector2 center =
    {
        (float)(px + CELL_SIZE / 2),
        (float)(py + CELL_SIZE / 2)
    };
    const bool isBigFood=(food.expValue>=1000);
    const float radius =isBigFood?CELL_SIZE*0.7f:CELL_SIZE/ 2.0f;

    if (food.type == 2)
    {
        // Special food: gold outer ring + selected food color inside.
        DrawCircleV(center, radius+1.0f, GOLD);
        DrawCircleV(center, radius - 1.0f, foodColor);
    }
    else if(food.type==1){
            DrawCircleV(center,radius,GOLD);
            DrawCircleV(center,radius-2.5f,foodColor);}
    else
    {
        // Normal food: simple circle in the selected food color.
        DrawCircleV(center, radius - 0.5f, foodColor);
        DrawCircleLines(
            (int)center.x,
            (int)center.y,
            radius - 0.5f,
            DARKGRAY
        );
    }

    // Draw the EXP value in the center, fitting it into the food cell.
    const char* valueText = TextFormat("%d", food.expValue);
    int fontSize = 11;
    const int maxTextWidth=isBigFood?(int)(radius*2)-4:CELL_SIZE-2;
    while (fontSize > 7 &&
           MeasureTextClean(valueText, fontSize) >maxTextWidth)
    {
        fontSize--;
    }

    const int textWidth = MeasureTextClean(valueText, fontSize);
    const int brightness =
        (foodColor.r * 299 + foodColor.g * 587 + foodColor.b * 114) / 1000;
    const Color textColor = (brightness > 150) ? BLACK : WHITE;

    DrawTextClean(
        valueText,
        (int)center.x - textWidth / 2,
        (int)center.y - fontSize / 2,
        fontSize,
        textColor
    );
}

// ------------------------------------------------------------
// Green snake skin (shaded tube body, diamond scales, detailed head)
// Index 0 = head ... last index = tail. Works for the real snake and
// for the animated preview in Settings (positions are pixel centers).
// ------------------------------------------------------------
const Color SKIN_OUTLINE = { 8, 44, 18, 255 };
const Color SKIN_DARK    = { 22, 92, 40, 255 };
const Color SKIN_DARK2   = { 28, 104, 46, 255 };
const Color SKIN_SHADE   = { 34, 120, 50, 255 };
const Color SKIN_MID     = { 58, 172, 74, 255 };
const Color SKIN_SCALE   = { 72, 190, 86, 255 };
const Color SKIN_LIGHT   = { 120, 222, 104, 255 };
const Color SKIN_HEAD    = { 66, 180, 82, 255 };
const Color SKIN_BASE    = { 52, 168, 70, 255 };

float SkinDistance(Vector2 a, Vector2 b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

// ------------------------------------------------------------
// Art skin: glowing green fire snake built from the artwork
//   SkinHead.png  - head (open mouth, tongue)
//   SkinBody.png  - two scale patches (128x128 each), drawn as a tube
//   SkinFlame.png - green flame wisp (drawn additively)
//   SkinGlow.png  - soft green glow (drawn additively)
// If any of the files is missing, the procedural green skin is used.
// ------------------------------------------------------------
// ------------------------------------------------------------
// Recoloring of the art skin (hue shift), used by the color swatches
// ------------------------------------------------------------
void RgbToHsv(float r, float g, float b, float& h, float& s, float& v)
{
    float mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    float mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    float d = mx - mn;
    h = 0.0f;
    if (d > 0.00001f)
    {
        if (mx == r)      h = std::fmod((g - b) / d, 6.0f);
        else if (mx == g) h = (b - r) / d + 2.0f;
        else              h = (r - g) / d + 4.0f;
        h *= 60.0f;
        if (h < 0.0f) h += 360.0f;
    }
    s = (mx > 0.0f) ? d / mx : 0.0f;
    v = mx;
}

Color ShiftColor(Color p, float hueShift, float satMul)
{
    float h, s, v;
    RgbToHsv(p.r / 255.0f, p.g / 255.0f, p.b / 255.0f, h, s, v);
    h = std::fmod(h + hueShift + 720.0f, 360.0f);
    s *= satMul;
    if (s > 1.0f) s = 1.0f;

    float c = v * s;
    float hp = h / 60.0f;
    float x = c * (1.0f - std::fabs(std::fmod(hp, 2.0f) - 1.0f));
    float m = v - c;
    float r = 0, g = 0, b = 0;
    int k = (int)hp % 6;
    if (k == 0)      { r = c; g = x; }
    else if (k == 1) { r = x; g = c; }
    else if (k == 2) { g = c; b = x; }
    else if (k == 3) { g = x; b = c; }
    else if (k == 4) { r = x; b = c; }
    else             { r = c; b = x; }

    Color out;
    out.r = (unsigned char)((r + m) * 255.0f + 0.5f);
    out.g = (unsigned char)((g + m) * 255.0f + 0.5f);
    out.b = (unsigned char)((b + m) * 255.0f + 0.5f);
    out.a = p.a;
    return out;
}

// Rebuilds the four skin textures from the untouched originals in the chosen color.
// GREEN = the original artwork colors.
void ApplySkinColor(Color target)
{
    if (!gSkinArt) return;

    bool isGreen = (target.r == 0 && target.g == 228 && target.b == 48);
    float shift = 0.0f;
    float satMul = 1.0f;
    if (!isGreen)
    {
        float h, s, v;
        RgbToHsv(target.r / 255.0f, target.g / 255.0f, target.b / 255.0f, h, s, v);
        shift = h - SKIN_ART_HUE;
        satMul = 0.35f + 0.65f * s;       // pale colors (ICE, PURPLE) stay a bit paler
    }

    Texture2D* tex[4] = { &gSkinHeadTex, &gSkinBodyTex, &gSkinFlameTex, &gSkinGlowTex };
    for (int k = 0; k < 4; k++)
    {
        Color* px = LoadImageColors(gSkinImg[k]);
        int count = gSkinImg[k].width * gSkinImg[k].height;
        if (!isGreen)
        {
            for (int i = 0; i < count; i++)
                px[i] = ShiftColor(px[i], shift, satMul);
        }
        UpdateTexture(*tex[k], px);
        UnloadImageColors(px);
        if (k < 3) GenTextureMipmaps(tex[k]);
    }

    Color rim = { 170, 245, 70, 255 };
    Color under = { 8, 42, 10, 255 };
    gSkinRim = isGreen ? rim : ShiftColor(rim, shift, satMul);
    gSkinUnder = isGreen ? under : ShiftColor(under, shift, satMul);
}

// Called when a snake color swatch is clicked in Settings.
void OnSnakeColorPicked(Color c)
{
    if (gSkinArt)
        ApplySkinColor(c);        // the art skin takes the new color
    else
        gSkin = SKIN_CLASSIC;     // procedural skin cannot be recolored
}

// ------------------------------------------------------------
// Art skin for the enemy snakes and the boss: the same artwork, recolored with the
// color of each enemy tier (red / orange / purple / cyan) and for the boss (purple + gold).
// Built once at start from the original images; if the skin images are missing the
// enemies are drawn with the normal colored cells.
// ------------------------------------------------------------
struct SkinSet
{
    Texture2D head, body, flame, glow;
    Color rim, under;
};
const int ENEMY_SKIN_VARIANTS = 5;                  // 4 enemy color tiers + the boss (last)
const Color ENEMY_SKIN_COLORS[ENEMY_SKIN_VARIANTS] =
{
    { 180, 45, 45, 255 },      // tier 1
    { 235, 115, 25, 255 },     // tier 2
    { 145, 55, 190, 255 },     // tier 3
    { 35, 185, 255, 255 },     // tier 4
    { 170, 70, 215, 255 }      // boss
};
SkinSet gEnemySkins[ENEMY_SKIN_VARIANTS];
bool gEnemyArtReady = false;

void BuildEnemySkins()
{
    if (!gSkinArt) return;

    for (int v = 0; v < ENEMY_SKIN_VARIANTS; v++)
    {
        Color target = ENEMY_SKIN_COLORS[v];
        float h, s, val;
        RgbToHsv(target.r / 255.0f, target.g / 255.0f, target.b / 255.0f, h, s, val);
        float shift = h - SKIN_ART_HUE;
        float satMul = 0.35f + 0.65f * s;

        SkinSet& set = gEnemySkins[v];
        Texture2D* slots[4] = { &set.head, &set.body, &set.flame, &set.glow };
        for (int k = 0; k < 4; k++)
        {
            Image copy = ImageCopy(gSkinImg[k]);
            Color* px = (Color*)copy.data;
            int count = copy.width * copy.height;
            for (int i = 0; i < count; i++) px[i] = ShiftColor(px[i], shift, satMul);
            *slots[k] = LoadTextureFromImage(copy);
            UnloadImage(copy);
            if (k < 3)
            {
                GenTextureMipmaps(slots[k]);
                SetTextureFilter(*slots[k], TEXTURE_FILTER_TRILINEAR);
            }
            else SetTextureFilter(*slots[k], TEXTURE_FILTER_BILINEAR);
        }
        set.rim = ShiftColor(Color{ 170, 245, 70, 255 }, shift, satMul);
        set.under = ShiftColor(Color{ 8, 42, 10, 255 }, shift, satMul);
        if (v == ENEMY_SKIN_VARIANTS - 1) set.rim = Color{ 255, 205, 70, 255 };   // boss: gold frame
    }
    gEnemyArtReady = true;
}

void UnloadEnemySkins()
{
    if (!gEnemyArtReady) return;
    for (int v = 0; v < ENEMY_SKIN_VARIANTS; v++)
    {
        UnloadTexture(gEnemySkins[v].head);
        UnloadTexture(gEnemySkins[v].body);
        UnloadTexture(gEnemySkins[v].flame);
        UnloadTexture(gEnemySkins[v].glow);
    }
    gEnemyArtReady = false;
}


void DrawSkinSprite(Texture2D tex, Rectangle src, Vector2 center, float w, float h, float rot, Color tint)
{
    Rectangle dst = { center.x, center.y, w, h };
    DrawTexturePro(tex, src, dst, Vector2{ w * 0.5f, h * 0.5f }, rot, tint);
}

// Pixel centers of the snake. The skin glides between the previous and the
// current cell (gMoveT = progress of the current step, 0..1).
void BuildSnakeCenters(const Snake& snake, Vector2* out)
{
    float t = gMoveT;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    for (int i = 0; i < snake.length; i++)
    {
        float cx = (float)(BOARD_X + snake.x[i] * CELL_SIZE + CELL_SIZE / 2);
        float cy = (float)(BOARD_Y + snake.y[i] * CELL_SIZE + CELL_SIZE / 2);

        if (i < gPrevSnake.length)
        {
            float px = (float)(BOARD_X + gPrevSnake.x[i] * CELL_SIZE + CELL_SIZE / 2);
            float py = (float)(BOARD_Y + gPrevSnake.y[i] * CELL_SIZE + CELL_SIZE / 2);

            // do not glide across the screen when the snake wraps around
            if (std::fabs(cx - px) <= CELL_SIZE * 1.5f && std::fabs(cy - py) <= CELL_SIZE * 1.5f)
            {
                cx = px + (cx - px) * t;
                cy = py + (cy - py) * t;
            }
        }
        out[i] = Vector2{ cx, cy };
    }
}

void DrawArtSnakeSet(const Vector2* c, int n, float size, int headDx, int headDy,
                     Texture2D headTex, Texture2D bodyTex, Texture2D flameTex, Texture2D glowTex,
                     Color rimColor, Color underColor)
{
    const float RAD = 57.29578f;
    float time = (float)GetTime();
    if (headDx == 0 && headDy == 0) headDx = 1;

    // thin tail: the last 8 segments get thicker step by step
    auto taper = [&](int i) -> float
    {
        float k = (float)(n - 1 - i) / 8.0f;
        if (k > 1.0f) k = 1.0f;
        return 0.55f + 0.45f * k;
    };

    Rectangle glowSrc = { 0, 0, (float)glowTex.width, (float)glowTex.height };

    // 1) glow + 2) flames (additive, behind the body)
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = n - 1; i >= 0; i -= 2)
        DrawSkinSprite(glowTex, glowSrc, c[i], size * 3.0f, size * 3.0f, 0.0f, Color{ 255, 255, 255, 72 });

    for (int i = 2; i < n; i += 3)
    {
        float tp = taper(i);
        float wob = 0.85f + 0.25f * std::sin(time * 6.0f + (float)i);
        float hh = size * 2.1f * wob * tp;
        float ww = size * 1.7f * tp;
        float sway = 7.0f * std::sin(time * 4.0f + (float)i * 1.7f);
        float flick = 0.75f + 0.25f * std::sin(time * 7.0f + (float)i);

        Rectangle src = { 0, 0, (float)flameTex.width, (float)flameTex.height };
        if (i % 2 == 1) src.width = -src.width;            // mirror every second flame

        DrawSkinSprite(flameTex, src, Vector2{ c[i].x, c[i].y - hh * 0.38f },
                       ww, hh, sway, Color{ 255, 255, 255, (unsigned char)(158.0f * flick) });
    }
    EndBlendMode();

    // 3) body as one continuous tube of overlapping scale discs
    static Vector2 tubePos[MAX_SNAKE * 6 + 16];
    static float   tubeW[MAX_SNAKE * 6 + 16];
    static float   tubeAng[MAX_SNAKE * 6 + 16];
    static int     tubeVar[MAX_SNAKE * 6 + 16];
    int count = 0;

    for (int i = n - 1; i >= 1; i--)
    {
        float w0 = size * 1.18f * taper(i);
        Vector2 a = c[i];
        Vector2 b = c[i - 1];
        float d = SkinDistance(a, b);
        bool linked = d < 1.6f * size;                      // false when the snake wraps
        int steps = linked ? (int)(d / (size * 0.30f) + 0.5f) : 1;
        if (steps < 1) steps = 1;
        if (steps > 5) steps = 5;
        float ang = linked ? std::atan2(b.y - a.y, b.x - a.x) * RAD : 0.0f;

        for (int j = 0; j < steps; j++)
        {
            float f = linked ? (float)j / (float)steps : 0.0f;
            tubePos[count] = Vector2{ a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f };
            tubeW[count] = w0;
            tubeAng[count] = ang;
            tubeVar[count] = i & 1;
            count++;
        }
    }

    Color lime = rimColor;
    Color under = underColor;
    for (int k = 0; k < count; k++)
        DrawCircleV(tubePos[k], tubeW[k] * 0.5f + size * 0.10f, lime);      // neon outline
    for (int k = 0; k < count; k++)
        DrawCircleV(tubePos[k], tubeW[k] * 0.5f, under);                    // dark base
    for (int k = 0; k < count; k++)
    {
        Rectangle src = { tubeVar[k] * 128.0f, 0.0f, 128.0f, 128.0f };
        DrawSkinSprite(bodyTex, src, tubePos[k], tubeW[k] * 1.12f, tubeW[k] * 1.12f, tubeAng[k], WHITE);
    }

    // 4) head sprite, rotated to the moving direction
    Vector2 h = c[0];
    float len = std::sqrt((float)(headDx * headDx + headDy * headDy));
    float dx = headDx / len;
    float dy = headDy / len;
    float ang = std::atan2((float)headDy, (float)headDx) * RAD;
    bool flip = (headDx < 0);                               // keep the jaw below when going left

    float dw = size * 3.4f;
    float s = dw / (float)headTex.width;
    float dh = (float)headTex.height * s;
    Rectangle src = { 0, 0, (float)headTex.width, flip ? -(float)headTex.height : (float)headTex.height };
    Rectangle dst = { h.x, h.y, dw, dh };
    Vector2 origin = { SKIN_HEAD_ANCHOR_X * s,
                       (flip ? ((float)headTex.height - SKIN_HEAD_ANCHOR_Y) : SKIN_HEAD_ANCHOR_Y) * s };
    DrawTexturePro(headTex, src, dst, origin, ang, WHITE);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawSkinSprite(glowTex, glowSrc, Vector2{ h.x + dx * size * 0.6f, h.y + dy * size * 0.6f },
                   size * 3.2f, size * 3.2f, 0.0f, Color{ 255, 255, 255, 90 });
    EndBlendMode();
}

// the snake of the player
void DrawArtSnake(const Vector2* c, int n, float size, int headDx, int headDy)
{
    DrawArtSnakeSet(c, n, size, headDx, headDy, gSkinHeadTex, gSkinBodyTex, gSkinFlameTex, gSkinGlowTex, gSkinRim, gSkinUnder);
}

void DrawSkinSnake(const Vector2* c, int n, float size, int headDx, int headDy)
{
    if (n <= 0) return;
    if (gSkinArt)
    {
        DrawArtSnake(c, n, size, headDx, headDy);
        return;
    }
    if (headDx == 0 && headDy == 0) headDx = 1;

    // Body gets thinner toward the tail.
    auto widthAt = [&](int i) -> float
    {
        float t = (n > 1) ? (float)i / (float)(n - 1) : 0.0f;
        return size * (0.88f - 0.42f * t);
    };
    // Segments are joined only when they touch (not across a screen wrap).
    auto linked = [&](int i) -> bool
    {
        return i + 1 < n && SkinDistance(c[i], c[i + 1]) <= 1.6f * size;
    };

    // 1) outline
    for (int i = n - 1; i >= 0; i--)
    {
        float w = widthAt(i);
        DrawCircleV(c[i], w * 0.5f + 1.5f, SKIN_OUTLINE);
        if (linked(i))
        {
            float w2 = widthAt(i + 1);
            DrawLineEx(c[i], c[i + 1], (w > w2 ? w : w2) + 3.0f, SKIN_OUTLINE);
        }
    }

    // 2) dark base
    for (int i = n - 1; i >= 0; i--)
    {
        float w = widthAt(i);
        DrawCircleV(c[i], w * 0.5f, SKIN_SHADE);
        if (linked(i))
        {
            float w2 = widthAt(i + 1);
            DrawLineEx(c[i], c[i + 1], (w > w2 ? w : w2), SKIN_SHADE);
        }
    }

    // 3) mid tone, shifted to the upper-left (light direction)
    for (int i = n - 1; i >= 0; i--)
    {
        float w = widthAt(i);
        Vector2 a = { c[i].x - w * 0.05f, c[i].y - w * 0.08f };
        DrawCircleV(a, w * 0.38f, SKIN_MID);
        if (linked(i))
        {
            float w2 = widthAt(i + 1);
            Vector2 b = { c[i + 1].x - w2 * 0.05f, c[i + 1].y - w2 * 0.08f };
            DrawLineEx(a, b, (w > w2 ? w : w2) * 0.76f, SKIN_MID);
        }
    }

    // 4) bright ridge
    for (int i = n - 1; i >= 0; i--)
    {
        float w = widthAt(i);
        Vector2 a = { c[i].x - w * 0.14f, c[i].y - w * 0.18f };
        DrawCircleV(a, w * 0.17f, SKIN_LIGHT);
        if (linked(i))
        {
            float w2 = widthAt(i + 1);
            Vector2 b = { c[i + 1].x - w2 * 0.14f, c[i + 1].y - w2 * 0.18f };
            DrawLineEx(a, b, (w > w2 ? w : w2) * 0.34f, SKIN_LIGHT);
        }
    }

    // 5) diamond scales on the back
    for (int i = n - 1; i >= 1; i--)
    {
        float r = widthAt(i) * 0.36f;
        DrawPoly(c[i], 4, r, 0.0f, (i % 2 == 0) ? SKIN_DARK : SKIN_DARK2);
        DrawPoly(c[i], 4, r * 0.5f, 0.0f, SKIN_SCALE);
    }

    // 6) head
    Vector2 h = c[0];
    float len = std::sqrt((float)(headDx * headDx + headDy * headDy));
    float dx = headDx / len;
    float dy = headDy / len;
    float px = -dy;   // sideways direction
    float py = dx;

    auto at = [&](float forward, float side) -> Vector2
    {
        return Vector2{ h.x + dx * size * forward + px * size * side,
                        h.y + dy * size * forward + py * size * side };
    };

    const float partF[3] = { -0.04f, 0.36f, 0.60f };
    const float partR[3] = { 0.56f, 0.38f, 0.26f };
    for (int k = 0; k < 3; k++)
        DrawCircleV(at(partF[k], 0.0f), partR[k] * size + 1.5f, SKIN_OUTLINE);
    for (int k = 0; k < 3; k++)
        DrawCircleV(at(partF[k], 0.0f), partR[k] * size, SKIN_HEAD);

    // two dark stripes on the head
    for (int s = -1; s <= 1; s += 2)
        DrawLineEx(at(-0.30f, 0.22f * s), at(0.18f, 0.13f * s), size * 0.10f, SKIN_DARK);

    // eyes
    float er = size * 0.12f;
    if (er < 1.9f) er = 1.9f;
    for (int s = -1; s <= 1; s += 2)
    {
        Vector2 e = at(0.10f, 0.36f * s);
        DrawCircleV(e, er + 0.8f, SKIN_OUTLINE);
        DrawCircleV(e, er, Color{ 255, 226, 60, 255 });
        DrawCircleV(Vector2{ e.x + dx * er * 0.25f, e.y + dy * er * 0.25f },
                    er * 0.5f, Color{ 15, 15, 15, 255 });
    }

    // nostrils
    float nr = size * 0.04f;
    if (nr < 0.8f) nr = 0.8f;
    for (int s = -1; s <= 1; s += 2)
        DrawCircleV(at(0.60f, 0.08f * s), nr, SKIN_OUTLINE);

    // flicking tongue
    if (std::sin(GetTime() * 5.0) > 0.2)
    {
        Color tongue = { 230, 40, 60, 255 };
        float tw = size * 0.07f;
        if (tw < 1.5f) tw = 1.5f;
        Vector2 a = at(0.78f, 0.0f);
        Vector2 b = { a.x + dx * size * 0.5f, a.y + dy * size * 0.5f };
        DrawLineEx(a, b, tw, tongue);
        for (int s = -1; s <= 1; s += 2)
        {
            Vector2 f = { b.x + dx * size * 0.18f + px * size * 0.16f * s,
                          b.y + dy * size * 0.18f + py * size * 0.16f * s };
            DrawLineEx(b, f, tw, tongue);
        }
    }
}

// Small swatch shown in the Settings "Snake Color" row.
void DrawSkinSwatch(Rectangle rect, const char* label)
{
    bool clicked = CheckCollisionPointRec(GetUIMousePosition(), rect) &&
                   IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool selected = (gSkin == SKIN_GREEN);

    if (gSkinArt)
    {
        DrawRectangle((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height, SKIN_OUTLINE);
        Rectangle swatchSrc = { 0, 30, 128, 78 };
        DrawTexturePro(gSkinBodyTex, swatchSrc, rect, Vector2{ 0, 0 }, 0.0f, WHITE);
    }
    else
    {
    DrawRectangleGradientV((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height,
                               SKIN_LIGHT, SKIN_SHADE);
        for (int i = 0; i < 3; i++)
        {
            Vector2 center = { rect.x + rect.width * (0.2f + 0.3f * i), rect.y + rect.height * 0.5f };
            DrawPoly(center, 4, rect.height * 0.24f, 0.0f, SKIN_DARK);
            DrawPoly(center, 4, rect.height * 0.12f, 0.0f, SKIN_SCALE);
        }
    }
    DrawRectangleLinesEx(rect, selected ? 4 : 2, selected ? RAYWHITE : GRAY);
    DrawTextClean(label, (int)rect.x, (int)rect.y + (int)rect.height + 5, 16, RAYWHITE);

    if (clicked)
        gSkin = (gSkin == SKIN_GREEN) ? SKIN_CLASSIC : SKIN_GREEN;
}

void DrawSnake(const Snake& snake, Color snakeColor)
{
    if (gSkin == SKIN_GREEN)
    {
        Vector2 centers[MAX_SNAKE];
        BuildSnakeCenters(snake, centers);
        DrawSkinSnake(centers, snake.length, (float)CELL_SIZE, snake.dx, snake.dy);
        return;
    }

    for (int i = snake.length - 1; i >= 0; i--)
    {
        int px = BOARD_X + snake.x[i] * CELL_SIZE;
        int py = BOARD_Y + snake.y[i] * CELL_SIZE;

        Color segmentColor = (i == 0)
            ? snakeColor
            : ChangeBrightness(snakeColor, 0.82f);

        DrawSnakePixel(px, py, CELL_SIZE, segmentColor,
                       i == 0, snake.dx, snake.dy);
    }
}

// Closed rectangular route used only by the Settings screen preview.
// Every point is adjacent to the previous point, so the snake follows a
// continuous grid path and loops forever.
struct PreviewPoint
{
    int x;
    int y;
};

const PreviewPoint PREVIEW_ROUTE[] =
{
    { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 },
    { 5, 1 }, { 6, 1 }, { 7, 1 },
    { 7, 2 }, { 7, 3 }, { 7, 4 }, { 7, 5 },
    { 6, 5 }, { 5, 5 }, { 4, 5 }, { 3, 5 },
    { 2, 5 }, { 1, 5 },
    { 1, 4 }, { 1, 3 }, { 1, 2 }
};

const int PREVIEW_ROUTE_COUNT =
    (int)(sizeof(PREVIEW_ROUTE) / sizeof(PREVIEW_ROUTE[0]));
const int PREVIEW_SNAKE_LENGTH = 9;
const float PREVIEW_STEP_TIME = 0.16f;

void DrawSnakePreview(Rectangle panel, Color snakeColor, float animationTime)
{
    // Fixed preview background keeps the snake visible even when the player
    // changes the actual game background color.
    DrawRectangleRec(panel, MakeColor(27, 39, 56));
    DrawRectangleLinesEx(panel, 2.0f, MakeColor(85, 115, 145));

    DrawTextClean(Tr(TXT_PREVIEW_TITLE),
             (int)panel.x + 15, (int)panel.y + 12,
             18, RAYWHITE);
    DrawCircle((int)(panel.x + panel.width - 22),
               (int)(panel.y + 21), 7,
               (gSkin == SKIN_GREEN && !gSkinArt) ? SKIN_BASE : snakeColor);

    // Leave room for the title and footer, then fit a 9x7 virtual grid.
    float usableWidth = panel.width - 30.0f;
    float usableHeight = panel.height - 74.0f;
    float cellSizeFloat = usableWidth / 9.0f;
    float heightCellSize = usableHeight / 7.0f;
    if (heightCellSize < cellSizeFloat)
        cellSizeFloat = heightCellSize;

    int cellSize = (int)cellSizeFloat;
    if (cellSize < 12) cellSize = 12;

    float gridWidth = cellSize * 9.0f;
    float gridHeight = cellSize * 7.0f;

    int originX = (int)(panel.x + (panel.width - gridWidth) / 2.0f);
    int originY = (int)(panel.y + 38.0f +
                        (usableHeight - gridHeight) / 2.0f);

    // Fractional progress makes the preview move smoothly between cells.
    float phase = animationTime / PREVIEW_STEP_TIME;
    int completedSteps = (int)phase;
    float progress = phase - (float)completedSteps;
    int headIndex = completedSteps % PREVIEW_ROUTE_COUNT;

    Vector2 skinCenters[PREVIEW_SNAKE_LENGTH];
    int skinHeadDx = 1;
    int skinHeadDy = 0;

    // Draw tail first and head last, so the head is always on top.
    for (int segment = PREVIEW_SNAKE_LENGTH - 1; segment >= 0; segment--)
    {
        int routeIndex = (headIndex - segment) % PREVIEW_ROUTE_COUNT;
        if (routeIndex < 0)
            routeIndex += PREVIEW_ROUTE_COUNT;

        int nextIndex = (routeIndex + 1) % PREVIEW_ROUTE_COUNT;
        PreviewPoint from = PREVIEW_ROUTE[routeIndex];
        PreviewPoint to = PREVIEW_ROUTE[nextIndex];

        float gridX = (float)from.x + (float)(to.x - from.x) * progress;
        float gridY = (float)from.y + (float)(to.y - from.y) * progress;

        int px = originX + (int)(gridX * cellSize);
        int py = originY + (int)(gridY * cellSize);

        float brightness = 1.0f;
        if (segment > 0)
        {
            brightness = 0.84f - 0.12f *
                ((float)segment / (float)(PREVIEW_SNAKE_LENGTH - 1));
        }

        Color segmentColor = ChangeBrightness(snakeColor, brightness);
        int dx = to.x - from.x;
        int dy = to.y - from.y;

        if (gSkin == SKIN_GREEN)
        {
            skinCenters[segment] = Vector2{ px + cellSize * 0.5f, py + cellSize * 0.5f };
            if (segment == 0) { skinHeadDx = dx; skinHeadDy = dy; }
        }
        else
        {
            DrawSnakePixel(px, py, cellSize, segmentColor,
                           segment == 0, dx, dy);
        }
    }

    if (gSkin == SKIN_GREEN)
        DrawSkinSnake(skinCenters, PREVIEW_SNAKE_LENGTH, (float)cellSize, skinHeadDx, skinHeadDy);

    DrawTextClean(Tr(TXT_PREVIEW_NOTE),
             (int)panel.x + 15,
             (int)(panel.y + panel.height - 24),
             14, LIGHTGRAY);
}

// triangle that is visible whatever the winding order is
void DrawArrowTri(Vector2 a, Vector2 b, Vector2 c, Color color)
{
    DrawTriangle(a, b, c, color);
    DrawTriangle(a, c, b, color);
}

void DrawArrows()
{
    for (int i = 0; i < MAX_ARROWS; i++)
    {
        const Arrow& a = gArrows[i];
        if (!a.active) continue;

        Vector2 center = { BOARD_X + a.x * CELL_SIZE, BOARD_Y + a.y * CELL_SIZE };
        Vector2 dir = { (float)a.dx, (float)a.dy };
        Vector2 side = { -dir.y, dir.x };
        Color color = a.fromPlayer ? Color{ 120, 230, 255, 255 } : Color{ 255, 120, 40, 255 };

        Vector2 tail = { center.x - dir.x * 9.0f, center.y - dir.y * 9.0f };
        Vector2 neck = { center.x + dir.x * 5.0f, center.y + dir.y * 5.0f };
        Vector2 tip  = { center.x + dir.x * 11.0f, center.y + dir.y * 11.0f };
        DrawLineEx(tail, neck, 3.0f, color);
        DrawArrowTri(tip, Vector2{ neck.x + side.x * 4.0f, neck.y + side.y * 4.0f },
                     Vector2{ neck.x - side.x * 4.0f, neck.y - side.y * 4.0f }, color);
        DrawLineEx(tail, Vector2{ tail.x - dir.x * 3.0f + side.x * 3.0f, tail.y - dir.y * 3.0f + side.y * 3.0f }, 2.0f, color);
        DrawLineEx(tail, Vector2{ tail.x - dir.x * 3.0f - side.x * 3.0f, tail.y - dir.y * 3.0f - side.y * 3.0f }, 2.0f, color);
    }
}

// Pixel centers of an enemy; between two steps it glides from the previous cell to the current one.
void EnemyCenters(const Enemy& e, Vector2* out)
{
    float t = 1.0f - e.stepTimer / e.stepTime;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    for (int k = 0; k < e.length; k++)
    {
        float cx = BOARD_X + e.x[k] * CELL_SIZE + CELL_SIZE / 2.0f;
        float cy = BOARD_Y + e.y[k] * CELL_SIZE + CELL_SIZE / 2.0f;
        if (k < e.prevLength)
        {
            float px = BOARD_X + e.prevX[k] * CELL_SIZE + CELL_SIZE / 2.0f;
            float py = BOARD_Y + e.prevY[k] * CELL_SIZE + CELL_SIZE / 2.0f;
            cx = px + (cx - px) * t;
            cy = py + (cy - py) * t;
        }
        out[k] = Vector2{ cx, cy };
    }
}

// An enemy / boss drawn with the art skin in its own color (variant = color tier, last = boss)
void DrawEnemyArt(const Enemy& e, int variant)
{
    const SkinSet& s = gEnemySkins[variant];
    Vector2 centers[MAX_ENEMY_LENGTH + 1];
    EnemyCenters(e, centers);

    float size = e.isBoss ? CELL_SIZE * 1.3f : (float)CELL_SIZE;      // the boss is bigger
    DrawArtSnakeSet(centers, e.length, size, e.dx, e.dy, s.head, s.body, s.flame, s.glow, s.rim, s.under);

    if (e.hitFlash > 0.0f)                                            // white flash when it is hit
    {
        BeginBlendMode(BLEND_ADDITIVE);
        for (int k = 0; k < e.length; k++)
            DrawCircleV(centers[k], size * 0.62f, Color{ 255, 255, 255, 120 });
        EndBlendMode();
    }
}

// ------------------------------------------------------------
// Ability page: three elemental snakes (Fire / Ice / Poison), locked until you pay
// ELEMENT_UNLOCK_COST Level Up points. They use the same art skin, recolored.
// ------------------------------------------------------------
const Color ELEMENT_COLORS[ELEMENT_SNAKE_COUNT] =
{
    { 235, 95, 25, 255 },       // fire
    { 70, 190, 255, 255 },      // ice
    { 150, 60, 215, 255 }       // poison
};
const Color ELEMENT_ACCENT[ELEMENT_SNAKE_COUNT] =
{
    { 255, 130, 45, 255 },
    { 130, 220, 255, 255 },
    { 150, 255, 90, 255 }
};
SkinSet gElementSkins[ELEMENT_SNAKE_COUNT];
bool gElementArtReady = false;

void BuildElementSkins()
{
    if (!gSkinArt) return;
    for (int v = 0; v < ELEMENT_SNAKE_COUNT; v++)
    {
        Color target = ELEMENT_COLORS[v];
        float h, s, val;
        RgbToHsv(target.r / 255.0f, target.g / 255.0f, target.b / 255.0f, h, s, val);
        float shift = h - SKIN_ART_HUE;
        float satMul = 0.35f + 0.65f * s;

        SkinSet& set = gElementSkins[v];
        Texture2D* slots[4] = { &set.head, &set.body, &set.flame, &set.glow };
        for (int k = 0; k < 4; k++)
        {
            Image copy = ImageCopy(gSkinImg[k]);
            Color* px = (Color*)copy.data;
            int count = copy.width * copy.height;
            for (int i = 0; i < count; i++) px[i] = ShiftColor(px[i], shift, satMul);
            *slots[k] = LoadTextureFromImage(copy);
            UnloadImage(copy);
            if (k < 3)
            {
                GenTextureMipmaps(slots[k]);
                SetTextureFilter(*slots[k], TEXTURE_FILTER_TRILINEAR);
            }
            else SetTextureFilter(*slots[k], TEXTURE_FILTER_BILINEAR);
        }
        set.rim = ShiftColor(Color{ 170, 245, 70, 255 }, shift, satMul);
        set.under = ShiftColor(Color{ 8, 42, 10, 255 }, shift, satMul);
    }
    gElementSkins[ELEMENT_FIRE].rim = Color{ 255, 170, 40, 255 };
    gElementSkins[ELEMENT_ICE].rim = Color{ 200, 240, 255, 255 };
    gElementSkins[ELEMENT_POISON].rim = Color{ 120, 255, 70, 255 };
    gElementArtReady = true;
}

void UnloadElementSkins()
{
    if (!gElementArtReady) return;
    for (int v = 0; v < ELEMENT_SNAKE_COUNT; v++)
    {
        UnloadTexture(gElementSkins[v].head);
        UnloadTexture(gElementSkins[v].body);
        UnloadTexture(gElementSkins[v].flame);
        UnloadTexture(gElementSkins[v].glow);
    }
    gElementArtReady = false;
}

// Position of the cards on the right of the player status window
Rectangle ElementCardRect(int i)   { return Rectangle{ 430.0f, 15.0f + i * 170.0f, 550.0f, 160.0f }; }
Rectangle ElementArtRect(int i)    { Rectangle c = ElementCardRect(i); return Rectangle{ c.x + 8, c.y + 8, 240, 144 }; }
Rectangle ElementUnlockRect(int i) { Rectangle c = ElementCardRect(i); return Rectangle{ c.x + 266, c.y + 100, 270, 46 }; }

float ElementRandom(int n)         // fixed pseudo random number 0..1 for the particles
{
    float v = std::sin((float)n * 12.9898f) * 43758.5453f;
    return v - std::floor(v);
}

// fire embers, ice flakes or poison bubbles inside the picture area
void DrawElementParticles(Rectangle a, int element, float t)
{
    for (int k = 0; k < 14; k++)
    {
        float phase = std::fmod(t * (0.22f + 0.18f * ElementRandom(k + 40)) + ElementRandom(k), 1.0f);
        float x = a.x + 14.0f + ElementRandom(k + 7) * (a.width - 28.0f) + 6.0f * std::sin(t * 2.0f + (float)k);
        if (element == ELEMENT_FIRE)
        {
            float y = a.y + a.height - 10.0f - phase * (a.height - 20.0f);
            DrawCircleV(Vector2{ x, y }, 1.5f + 2.0f * ElementRandom(k + 3), Color{ 255, (unsigned char)(150 + 80 * ElementRandom(k)), 50, (unsigned char)(220 * (1.0f - phase)) });
        }
        else if (element == ELEMENT_ICE)
        {
            float y = a.y + 10.0f + phase * (a.height - 20.0f);
            DrawPoly(Vector2{ x, y }, 4, 2.5f + 3.0f * ElementRandom(k + 3), t * 50.0f + k * 33.0f, Color{ 215, 242, 255, (unsigned char)(230 * (1.0f - 0.6f * phase)) });
        }
        else
        {
            float y = a.y + a.height - 10.0f - phase * (a.height - 20.0f);
            float r = 3.0f + 4.0f * ElementRandom(k + 3);
            DrawCircleV(Vector2{ x, y }, r, Color{ 110, 255, 70, 55 });
            DrawCircleLines((int)x, (int)y, r, Color{ 170, 255, 120, (unsigned char)(200 * (1.0f - phase)) });
            DrawCircleV(Vector2{ x - r * 0.35f, y - r * 0.35f }, 1.2f, Color{ 240, 255, 230, (unsigned char)(220 * (1.0f - phase)) });
        }
    }
}

// padlock drawn with shapes
void DrawPadlock(Vector2 c, float size)
{
    Color gold = { 255, 205, 70, 255 };
    DrawRing(Vector2{ c.x, c.y - size * 0.22f }, size * 0.26f, size * 0.38f, 180.0f, 360.0f, 24, gold);       // shackle
    DrawRectangle((int)(c.x - size * 0.38f), (int)(c.y - size * 0.22f), (int)(size * 0.12f), (int)(size * 0.22f), gold);
    DrawRectangle((int)(c.x + size * 0.26f), (int)(c.y - size * 0.22f), (int)(size * 0.12f), (int)(size * 0.22f), gold);
    DrawRectangle((int)(c.x - size * 0.5f), (int)(c.y - size * 0.02f), (int)size, (int)(size * 0.66f), gold);   // body
    DrawRectangleLinesEx(Rectangle{ c.x - size * 0.5f, c.y - size * 0.02f, size, size * 0.66f }, 2.0f, Color{ 120, 80, 10, 255 });
    DrawCircleV(Vector2{ c.x, c.y + size * 0.24f }, size * 0.09f, Color{ 60, 40, 5, 255 });                     // keyhole
    DrawRectangle((int)(c.x - size * 0.03f), (int)(c.y + size * 0.26f), (int)(size * 0.06f), (int)(size * 0.2f), Color{ 60, 40, 5, 255 });
}

// one elemental snake slithering in its picture area; dimmed with a padlock while locked
void DrawElementSnake(Rectangle a, int element, bool unlocked, float t)
{
    DrawRectangleRec(a, Color{ 8, 12, 16, 255 });

    const int n = 12;
    const float size = 15.0f;
    Vector2 c[n];
    float headX = a.x + a.width - 58.0f;
    float cy = a.y + a.height / 2.0f + 8.0f;
    for (int i = 0; i < n; i++)
    {
        float k = (float)i / (float)(n - 1);
        c[i] = Vector2{ headX - i * 14.0f, cy + 22.0f * std::sin(t * 2.4f - i * 0.6f) * (0.35f + 0.65f * k) };
    }

    if (gElementArtReady)
    {
        const SkinSet& s = gElementSkins[element];
        DrawArtSnakeSet(c, n, size, 1, 0, s.head, s.body, s.flame, s.glow, s.rim, s.under);
    }
    else
    {
        for (int i = n - 1; i >= 0; i--)                    // no skin images: plain colored snake
            DrawCircleV(c[i], (i == 0) ? 11.0f : 8.0f, ELEMENT_COLORS[element]);
    }
    DrawElementParticles(a, element, t);

    if (gElementFlash[element] > 0.0f)                        // flash after unlocking
    {
        DrawRectangleRec(a, Color{ 255, 255, 255, (unsigned char)(200 * gElementFlash[element]) });
        gElementFlash[element] -= GetFrameTime() * 1.6f;
        if (gElementFlash[element] < 0.0f) gElementFlash[element] = 0.0f;
    }

    if (!unlocked)
    {
        DrawRectangleRec(a, Color{ 5, 8, 12, 175 });
        DrawPadlock(Vector2{ a.x + a.width / 2.0f, a.y + a.height / 2.0f - 6.0f }, 44.0f);
    }
    DrawRectangleLinesEx(a, 2.0f, unlocked ? ELEMENT_ACCENT[element] : Color{ 80, 88, 84, 255 });
}

// The three cards: picture, name, state and the unlock button
void DrawElementCards(int levelUpPoints)
{
    const TextId names[ELEMENT_SNAKE_COUNT] = { TXT_FIRE_SNAKE, TXT_ICE_SNAKE, TXT_POISON_SNAKE };
    float t = (float)GetTime();

    for (int i = 0; i < ELEMENT_SNAKE_COUNT; i++)
    {
        Rectangle card = ElementCardRect(i);
        bool unlocked = gElementUnlocked[i];
        Color accent = ELEMENT_ACCENT[i];

        DrawRectangleRec(card, Color{ 18, 22, 30, 235 });
        DrawRectangleLinesEx(card, 2.0f, unlocked ? accent : Color{ 90, 100, 95, 255 });
        DrawElementSnake(ElementArtRect(i), i, unlocked, t);

        int x = (int)card.x + 266;
        DrawTextClean(Tr(names[i]), x, (int)card.y + 12, 28, unlocked ? accent : Color{ 170, 175, 172, 255 });

        if (unlocked)
        {
            DrawTextClean(Tr(TXT_UNLOCKED), x, (int)card.y + 56, 22, Color{ 120, 235, 110, 255 });
            continue;
        }

        DrawTextClean(Tr(TXT_LOCKED), x, (int)card.y + 48, 20, Color{ 235, 90, 80, 255 });
        DrawTextClean(TextFormat(Tr(TXT_UNLOCK_COST), ELEMENT_UNLOCK_COST), x, (int)card.y + 72, 16, LIGHTGRAY);

        Rectangle b = ElementUnlockRect(i);
        bool canBuy = levelUpPoints >= ELEMENT_UNLOCK_COST;
        DrawRectangleRec(b, canBuy ? Color{ 35, 65, 35, 255 } : Color{ 35, 35, 35, 220 });
        DrawRectangleLinesEx(b, 2.0f, canBuy ? Color{ 150, 210, 100, 255 } : GRAY);
        const char* label = canBuy ? Tr(TXT_UNLOCK) : TextFormat(Tr(TXT_NEED_MORE), ELEMENT_UNLOCK_COST - levelUpPoints);
        int size = canBuy ? 22 : 17;
        DrawTextCentered(label, (int)(b.x + b.width / 2), (int)(b.y + b.height / 2 - size / 2 - 1), size, canBuy ? YELLOW : GRAY);
    }
}

// Show only the Boss titles that the player has actually earned.
void DrawBossAchievementTitles()
{
    const TextId titleIds[4] = {
        TXT_ACH_SNAKE_KILLER,
        TXT_ACH_VIPER_HUNTER,
        TXT_ACH_SERPENT_NIGHTMARE,
        TXT_ACH_DRAGON_SLAYER
    };
    const int bits[4] = { 1 << 0, 1 << 1, 1 << 2, 1 << 3 };
    const int bonuses[4] = { 20, 40, 60, 80 };
    const Color colors[4] = {
        Color{ 130, 235, 120, 255 },
        Color{ 100, 220, 210, 255 },
        Color{ 255, 205, 85, 255 },
        Color{ 205, 145, 255, 255 }
    };

    int y = 455;
    for (int i = 0; i < 4; i++)
    {
        if ((gBossAchievementMask & bits[i]) == 0) continue;

        const char* title = Tr(titleIds[i]);
        DrawTextClean(title, 90, y, 15, colors[i]);

        int titleWidth = MeasureTextClean(title, 15);
        DrawTextClean(TextFormat("+%d%% DAMAGE", bonuses[i]),
                      90 + titleWidth + 8, y + 1, 13, colors[i]);

        y += 25;
    }
}

void DrawEnemies(int playerLevel)
{
    const Color enemyColors[4]={
        Color{180,45,45,255},
        Color{235,115,25,255},
        Color{145,55,190,255},
        Color{35,185,255,255}};
        int colorIndex=0;
        if(playerLevel>=ENEMY_START_LEVEL){
                colorIndex=((playerLevel-ENEMY_START_LEVEL)/20)%4;}
        Color baseColor=enemyColors[colorIndex];
        for(int i=0;i<MAX_ENEMIES;i++){
                const Enemy& e=gEnemies[i];
                if(!e.alive)continue;
    if (gEnemyArtReady) DrawEnemyArt(e, e.isBoss ? ENEMY_SKIN_VARIANTS - 1 : colorIndex);   // art skin in the enemy color
    else
    for (int k=e.length-1;k>=0;k--)
    {
        Color segBase=e.isBoss?Color{170,70,215,255}:baseColor;   // bosses are purple with a gold frame
        Color c=segBase;
        if (k>0){
                float t=0.85f-0.25f*(float)k/(float)e.targetLength;
                c=Color{(unsigned char)(segBase.r*t),(unsigned char)(segBase.g*t),(unsigned char)(segBase.b*t),255};}
        if(e.hitFlash>0.0f)c=Color{
                255,255,255,255};
            DrawSnakePixel(BOARD_X + e.x[k] * CELL_SIZE, BOARD_Y + e.y[k] * CELL_SIZE, CELL_SIZE, c, k == 0, e.dx, e.dy);
            if (e.isBoss) DrawRectangleLinesEx(Rectangle{ (float)(BOARD_X + e.x[k] * CELL_SIZE), (float)(BOARD_Y + e.y[k] * CELL_SIZE), (float)CELL_SIZE, (float)CELL_SIZE }, 2.0f, GOLD);
        }

        // HP bar + level above the head
        float bx = (float)(BOARD_X + e.x[0] * CELL_SIZE) - 6.0f;
        float by = (float)(BOARD_Y + e.y[0] * CELL_SIZE) - 9.0f;
        float frac = (float)e.hp / (float)e.maxHp;
        if (frac < 0.0f) frac = 0.0f;
        DrawRectangle((int)bx, (int)by, CELL_SIZE + 12, 5, Color{ 10, 10, 10, 220 });
        DrawRectangle((int)bx + 1, (int)by + 1, (int)((CELL_SIZE + 10) * frac), 3, Color{ 235, 70, 60, 255 });
        DrawTextClean(TextFormat("Lv.%d", e.level), (int)bx, (int)by - 13, 12, e.isBoss ? GOLD : YELLOW);
        if (e.isBoss) DrawTextClean(Tr(TXT_BOSS), (int)bx + 48, (int)by - 13, 12, GOLD);
    }
}

// Big HP bar of the boss at the bottom of the screen
void DrawBossBar()
{
    int bi = BossIndex();
    if (bi < 0) return;
    const Enemy& e = gEnemies[bi];

    float w = 420.0f, h = 20.0f;
    float x = BASE_SCREEN_WIDTH / 2.0f - w / 2.0f, y = 656.0f;
    float frac = (float)e.hp / (float)e.maxHp;
    if (frac < 0.0f) frac = 0.0f;

    DrawRectangle((int)x, (int)y, (int)w, (int)h, Color{ 10, 10, 14, 235 });
    DrawRectangle((int)x + 2, (int)y + 2, (int)((w - 4.0f) * frac), (int)h - 4, Color{ 170, 70, 215, 255 });
    DrawRectangleLinesEx(Rectangle{ x, y, w, h }, 2.0f, GOLD);

    DrawTextClean(Tr(TXT_BOSS), (int)x + 8, (int)y + 2, 15, GOLD);
    const char* lv = TextFormat("Lv.%d", e.level);
    DrawTextClean(lv, (int)(x + w - 8 - MeasureTextClean(lv, 15)), (int)y + 2, 15, GOLD);
    const char* hpText = TextFormat("%d/%d", e.hp < 0 ? 0 : e.hp, e.maxHp);
    DrawTextClean(hpText, (int)(x + w / 2 - MeasureTextClean(hpText, 15) / 2), (int)y + 2, 15, RAYWHITE);
}

void DrawEnemyEffects()
{
    if (gHurtFlash > 0.0f)
        DrawRectangle(0, 0, BASE_SCREEN_WIDTH, BASE_SCREEN_HEIGHT, Color{ 255, 0, 0, (unsigned char)(70.0f * gHurtFlash) });
    if (gHurtPopupTimer > 0.0f)
    {
        float rise = 34.0f * (1.0f - gHurtPopupTimer);
        DrawTextClean(TextFormat("-%d", gHurtPopupValue), (int)gHurtPopupPos.x, (int)(gHurtPopupPos.y - 26.0f - rise), 28,
                      Color{ 255, 90, 90, (unsigned char)(255.0f * gHurtPopupTimer) });
    }
    if(gPlayerDamagePopupTimer>0.0f){
        float rise=28.0f*(1.0f-gPlayerDamagePopupTimer);
        unsigned char alpha=(unsigned char)(255.0f*gPlayerDamagePopupTimer);
        const char* damageText=TextFormat("DAMAGE -%d",gPlayerDamagePopupValue);
        int textWidth=MeasureTextClean(damageText,18,-1);
        DrawTextClean(damageText,(int)gPlayerDamagePopupPos.x-textWidth/2,(int)(gPlayerDamagePopupPos.y-28.0f-rise),18,Color{255,190,60,alpha},-1);}
    if (gEnemyBanner > 0.0f)
    {
        int alpha = (gEnemyBanner > 0.5f) ? 255 : (int)(255.0f * gEnemyBanner / 0.5f);
        DrawRectangle(BOARD_X + 150, BOARD_Y + 10, BOARD_COLS * CELL_SIZE - 300, 44, Color{ 0, 0, 0, (unsigned char)(alpha * 0.6f) });
        DrawTextCentered(Tr(TXT_ENEMY_WARNING), BASE_SCREEN_WIDTH / 2, BOARD_Y + 18, 26, Color{ 255, 90, 80, (unsigned char)alpha });
    }
    if (gBossBanner > 0.0f)
    {
        int alpha = (gBossBanner > 0.5f) ? 255 : (int)(255.0f * gBossBanner / 0.5f);
        DrawRectangle(BOARD_X + 150, BOARD_Y + 64, BOARD_COLS * CELL_SIZE - 300, 44, Color{ 0, 0, 0, (unsigned char)(alpha * 0.6f) });
        DrawTextCentered(Tr(TXT_BOSS_WARNING), BASE_SCREEN_WIDTH / 2, BOARD_Y + 72, 26, Color{ 255, 210, 60, (unsigned char)alpha });
    }
}

// EXP bar: fills smoothly as the EXP of the current level grows.
// Returns the fill shown right now (0..1).
float DrawExpBar(float x, float y, float w, float h, int exp, int expRequired, int level)
{
    static float shown = 0.0f;       // what the bar currently shows (eases toward the real value)
    static int lastLevel = 1;

    float target = (expRequired > 0) ? (float)exp / (float)expRequired : 0.0f;
    if (target < 0.0f) target = 0.0f;
    if (target > 1.0f) target = 1.0f;

    if (level != lastLevel)          // new level or new game: the bar starts again
    {
        shown = 0.0f;
        lastLevel = level;
    }

    float k = GetFrameTime() * 10.0f;
    if (k > 1.0f) k = 1.0f;
    shown += (target - shown) * k;

    // background + border
    DrawRectangleRec(Rectangle{ x, y, w, h }, Color{ 10, 14, 12, 235 });

    // fill (a little brighter when the bar is almost full)
    float fillW = (w - 4.0f) * shown;
    if (fillW > 0.5f)
    {
        unsigned char boost = 0;
        if (shown > 0.85f) boost = (unsigned char)(30.0f + 30.0f * std::sin((float)GetTime() * 8.0f));
        DrawRectangleGradientH((int)(x + 2), (int)(y + 2), (int)fillW, (int)(h - 4),
                               Color{ 60, 190, 60, 255 },
                               Color{ (unsigned char)(190 + boost / 2), 255, 90, 255 });
    }

    DrawRectangleLinesEx(Rectangle{ x, y, w, h }, 2.0f, Color{ 90, 140, 70, 255 });
    return shown;
}

// Draw the player's current HP as a bar (0..maxHP).
void DrawHPBar(float x, float y, float w, float h, int hp, int maxHP)
{
    if (maxHP < 1) maxHP = MAX_HP;
    if (hp < 0) hp = 0;
    if (hp > maxHP) hp = maxHP;

    const float ratio = (float)hp / (float)maxHP;
    DrawRectangleRec(Rectangle{ x, y, w, h }, Color{ 10, 14, 12, 235 });

    const float fillW = (w - 4.0f) * ratio;
    if (fillW > 0.0f)
    {
        Color hpColor = (ratio > 0.5f) ? Color{ 70, 210, 80, 255 }
                                      : (ratio > 0.25f) ? Color{ 245, 190, 50, 255 }
                                                       : Color{ 230, 65, 65, 255 };
        DrawRectangle((int)(x + 2), (int)(y + 2), (int)fillW,
                      (int)(h - 4), hpColor);
    }

    DrawRectangleLinesEx(Rectangle{ x, y, w, h }, 2.0f,
                         Color{ 90, 140, 70, 255 });
    const char*hpText=TextFormat("%d/%d",hp,maxHP);
    float fontSize=12;
    float spacing=1;
    Vector2 textSize=MeasureTextEx(gFont,hpText,fontSize,spacing);
    DrawTextEx(gFont,hpText,Vector2{
               x+(w-textSize.x)/2,
               y+(h-textSize.y)/2},
               fontSize,
               spacing,
               WHITE);
}

void DrawGameInfo(int level, int exp, int expRequired, int score, int hp, int maxHP)
{
    // Player photo, name and level.
    DrawAvatar(Vector2{ 52, 50 }, 26.0f);
    DrawNameText(90, 18, 22, YELLOW, 190);
    DrawTextClean(TextFormat(Tr(TXT_LEVEL), level), 90, 48, 22, RAYWHITE);

    // HP row below the complete player profile block.
    DrawTextClean("HP", 20, 77, 17, RAYWHITE);
    DrawHPBar(54, 80, 125, 14, hp, maxHP);

    DrawTextClean(TextFormat(Tr(TXT_EXP), exp,expRequired), 320, 30, 25, RAYWHITE);
    DrawExpBar(320, 64, 230, 14, exp, expRequired, level);
    DrawTextClean(TextFormat(Tr(TXT_SCORE), score), 560, 30, 25, RAYWHITE);

    if (level >= 70)
        DrawTextClean(Tr(TXT_ALL_SIDES_OPEN), 760, 33, 18, YELLOW);
    else if (level >= 50)
        DrawTextClean(Tr(TXT_TOP_BOTTOM_OPEN), 760, 33, 18, YELLOW);
}

// ------------------------------------------------------------
// Persistent personal records
// ------------------------------------------------------------

void LoadRecords(int& bestLevel, int& bestScore)
{
    if (!FileExists("records.cfg")) return;

    char* data = LoadFileText("records.cfg");
    if (data == nullptr) return;

    int loadedLevel = 0;
    int loadedScore = 0;
    if (std::sscanf(data, "%d %d", &loadedLevel, &loadedScore) == 2)
    {
        bestLevel = (loadedLevel < 0) ? 0 : loadedLevel;
        bestScore = (loadedScore < 0) ? 0 : loadedScore;
    }

    UnloadFileText(data);
}

void SaveRecords(int bestLevel, int bestScore)
{
    char data[64];
    std::snprintf(data, sizeof(data), "%d %d", bestLevel, bestScore);
    SaveFileText("records.cfg", data);
}

void UpdateBestRecords(int level, int score, int& bestLevel, int& bestScore)
{
    bool changed = false;
    if (level > bestLevel) { bestLevel = level; changed = true; }
    if (score > bestScore) { bestScore = score; changed = true; }
    if (changed) SaveRecords(bestLevel, bestScore);
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

#ifdef __ANDROID__
#include "android_touch.h"
#endif

int main()
{
    std::srand((unsigned int)std::time(nullptr));
#ifdef __ANDROID__
    InitWindow(0, 0, "Snake");
    SetExitKey(0);
    chdir(GetAndroidApp()->activity->internalDataPath);   // save files
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake");
    SetWindowMinSize(BASE_SCREEN_WIDTH, BASE_SCREEN_HEIGHT);
#endif
    InitAudioDevice();
    Sound eatSound=LoadSound(GetAssetPath("eat.wav"));
    gFont=LoadFontEx(GetAssetPath("Poppins-Bold.ttf"),64,0,0);
    GenTextureMipmaps(&gFont.texture);
    SetTextureFilter(gFont.texture,TEXTURE_FILTER_TRILINEAR);
    {   // Persian font: ASCII + Arabic presentation forms (joined letters)
        int faCodepoints[512];
        int faCount = 0;
        for (int c = 32; c <= 126; c++) faCodepoints[faCount++] = c;
        for (int c = 0xFB50; c <= 0xFBFF; c++) faCodepoints[faCount++] = c;
        for (int c = 0xFE70; c <= 0xFEFC; c++) faCodepoints[faCount++] = c;
        gFontFa = LoadFontEx(GetAssetPath("DejaVuSans-Bold.ttf"), 64, faCodepoints, faCount);
        GenTextureMipmaps(&gFontFa.texture);
        SetTextureFilter(gFontFa.texture, TEXTURE_FILTER_TRILINEAR);
    }
    LoadLanguage();
    LoadProfile();

    // Art skin images (missing files => procedural green skin is used)
    {
        const char* skinFiles[4] = { "SkinHead.png", "SkinBody.png", "SkinFlame.png", "SkinGlow.png" };
        Texture2D* skinTex[4] = { &gSkinHeadTex, &gSkinBodyTex, &gSkinFlameTex, &gSkinGlowTex };
        for (int k = 0; k < 4; k++)
        {
            gSkinImg[k] = LoadImage(GetAssetPath(skinFiles[k]));
            if (gSkinImg[k].data == nullptr) continue;
            ImageFormat(&gSkinImg[k], PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            *skinTex[k] = LoadTextureFromImage(gSkinImg[k]);
        }
    }
    GenTextureMipmaps(&gSkinHeadTex);
    GenTextureMipmaps(&gSkinBodyTex);
    GenTextureMipmaps(&gSkinFlameTex);
    SetTextureFilter(gSkinHeadTex, TEXTURE_FILTER_TRILINEAR);
    SetTextureFilter(gSkinBodyTex, TEXTURE_FILTER_TRILINEAR);
    SetTextureFilter(gSkinFlameTex, TEXTURE_FILTER_TRILINEAR);
    SetTextureFilter(gSkinGlowTex, TEXTURE_FILTER_BILINEAR);
    gSkinArt = (gSkinHeadTex.id != 0 && gSkinBodyTex.id != 0 && gSkinFlameTex.id != 0 && gSkinGlowTex.id != 0);
    if (gSkinArt) BuildEnemySkins();
    if (gSkinArt) BuildElementSkins();     // fire / ice / poison snakes of the Ability page      // the same artwork in the colors of the enemies and the boss
    gButtonFrame=LoadTexture(GetAssetPath("ButtonFrame.png"));
    GenTextureMipmaps(&gButtonFrame);
    SetTextureFilter(gButtonFrame,TEXTURE_FILTER_TRILINEAR);
    Texture2D settingsTexture = { 0 };
    Image iconImage = LoadImage(GetAssetPath("SnakeSettings.png"));
    if (iconImage.data != nullptr)
    {
        ImageFormat(&iconImage, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color* pixels = (Color*)iconImage.data;
        for (int i = 0; i < iconImage.width * iconImage.height; i++)
        {
            int m = pixels[i].r;
            if (pixels[i].g > m) m = pixels[i].g;
            if (pixels[i].b > m) m = pixels[i].b;
            if (m < 35) pixels[i].a = 0;
            else if (m < 70) pixels[i].a = (unsigned char)((m - 35) * 255 / 35);
        }
        settingsTexture = LoadTextureFromImage(iconImage);
        UnloadImage(iconImage);
    }
    else
    {
        TraceLog(LOG_WARNING, "Settings image not found: assets/SnakeSettings.png");
    }
    if(settingsTexture.id==0){
            TraceLog(LOG_ERROR,"Settings image not loaded!");}
    else{
            TraceLog(LOG_INFO,"Settings image loaded successfully!");}
    Texture2D titleTexture=LoadTexture(GetAssetPath("SnakeTitle.png"));
    Texture2D abilityFrameTexture=LoadTexture(GetAssetPath("2250.png"));
    if(abilityFrameTexture.id!=0){
            GenTextureMipmaps(&abilityFrameTexture);
            SetTextureFilter(abilityFrameTexture,TEXTURE_FILTER_TRILINEAR);
                TraceLog(LOG_INFO,"Player StatusFrame loaded successfully!");}
                    else{
                            TraceLog(LOG_ERROR,"Player StatusFrame could not be loaded!");}
    Image windowIcon = LoadImage(GetAssetPath("MyGame_icon.png"));
    if(windowIcon.data!=nullptr){
            ImageFormat(
                        &windowIcon,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            SetWindowIcon(
                          windowIcon);
            UnloadImage(
                        windowIcon);}
    SetTargetFPS(60);

    GameState state = MENU;

    Color snakeColor = GREEN;
    Color foodColor = RED;
    Color backgroundColor = MakeColor(20, 20, 20);

    Snake snake{};
    Food food{};

    int hpUpgradeCount = 0;
    int damageUpgradeCount = 0;
    int levelUpPoints = 0;
    LoadPlayerUpgrades(hpUpgradeCount, damageUpgradeCount, levelUpPoints);
    LoadElementUnlocks();
    LoadBossAchievements();

    int maxHP = MAX_HP + hpUpgradeCount * HP_UPGRADE_AMOUNT;
    int level = 1;
    int exp = 0;
    int score = 0;
    int hp = maxHP;
    int playerDamage = GetPlayerArrowDamageWithBonuses(level, damageUpgradeCount);
    float moveTimer = 0.0f;

    // Checkpoints save run progress; permanent HP/Damage upgrades and unspent points stay separate.
    bool checkpointAvailable = false;
    int checkpointLevel = 1;
    int checkpointScore = 0;
    int checkpointHP = maxHP;
    int checkpointDamage = GetPlayerArrowDamage(1); // permanent damage upgrades are added on restore

    // Settings preview has its own timer and never changes the real game snake.
    float previewAnimationTime = 0.0f;

    int bestLevel = 0;
    int bestScore = 0;
    LoadRecords(bestLevel, bestScore);
    Rectangle settingsButtonRect={905,15,70,70};
    const Rectangle hpUpgradeButtonRect = {270, 250,34, 34 };
    const Rectangle damageUpgradeButtonRect = {270,300,34,34};
    while (!WindowShouldClose())
    {
#ifdef __ANDROID__
        PollActivityResults();
        const bool back = IsKeyPressed(KEY_BACK);
        if (state == PLAYING)
        {
            if (gPaused && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) gPaused = false;
            else if (back) gPaused = !gPaused;
            if (!IsWindowFocused()) gPaused = true;
        }
        else
        {
            gPaused = false;
            if (back)
            {
                if (state == PROFILE) state = SETTINGS;
                else if (state == MENU) break;
                else state = MENU;
            }
        }
#endif
        // A photo dropped on the window becomes the player photo (Profile page only)
        if (IsFileDropped())
        {
            FilePathList dropped = LoadDroppedFiles();
            if (state == PROFILE && dropped.count > 0 && IsImageFile(dropped.paths[0]))
                LoadAvatarFromFile(dropped.paths[0]);
            UnloadDroppedFiles(dropped);
        }

        // ====================================================
        // MENU
        // ====================================================
        if (state == MENU)
        {
            if(ButtonHit(Rectangle{392,405,216,50}))
            {
                // START always begins a completely new run.
                checkpointAvailable = false;
                checkpointLevel = 1;
                checkpointScore = 0;
                checkpointHP = maxHP;
                checkpointDamage = GetPlayerArrowDamage(1);

                ResetGame(snake, food, level, exp, score, moveTimer, hp, maxHP);
                playerDamage = GetPlayerArrowDamageWithBonuses(level, damageUpgradeCount);
                state = PLAYING;
            }

            if (ButtonHit(Rectangle{392,505,216,50}))
            {
                state =ABILITY;
            }
            if(ButtonHit(settingsButtonRect)){
                    state=SETTINGS;}
            if(ButtonHit(Rectangle{392,605,216,50})){
                    break;}
        }
        else if(state==ABILITY)
        {
            if (levelUpPoints > 0 && ButtonHit(hpUpgradeButtonRect))
            {
                levelUpPoints--;
                hpUpgradeCount++;
                maxHP += HP_UPGRADE_AMOUNT;

                // Increase current HP too, but do not revive a defeated player.
                if (hp > 0)
                {
                    hp += HP_UPGRADE_AMOUNT;
                    if (hp > maxHP) hp = maxHP;
                }

                // A purchased permanent HP upgrade also applies to the saved checkpoint.
                if (checkpointAvailable)
                {
                    checkpointHP += HP_UPGRADE_AMOUNT;
                    if (checkpointHP > maxHP) checkpointHP = maxHP;
                }

                SavePlayerUpgrades(hpUpgradeCount, damageUpgradeCount, levelUpPoints);
            }

            if (levelUpPoints > 0 && ButtonHit(damageUpgradeButtonRect))
            {
                levelUpPoints--;
                damageUpgradeCount++;
                playerDamage = GetPlayerArrowDamageWithBonuses(level, damageUpgradeCount);
                SavePlayerUpgrades(hpUpgradeCount, damageUpgradeCount, levelUpPoints);
            }

            // Elemental snakes: spend 500 Level Up points to unlock one
            for (int e = 0; e < ELEMENT_SNAKE_COUNT; e++)
            {
                if (!gElementUnlocked[e] && ButtonHit(ElementUnlockRect(e)) && TryUnlockElement(e, levelUpPoints))
                {
                    SavePlayerUpgrades(hpUpgradeCount, damageUpgradeCount, levelUpPoints);
                    SaveElementUnlocks();
                }
            }

            if (ButtonHit(Rectangle{392,585,216,60}))
                state = MENU;
        }
        // ====================================================
        // SETTINGS
        // ====================================================
        else if (state == SETTINGS)
        {
            // Use frame time so the preview speed is independent of FPS.
            previewAnimationTime += GetFrameTime();

            if (ButtonHit(Rectangle{392,560,216, 60 }))
            {
                state = MENU;
            }

            if (ButtonHit(Rectangle{82, 560, 216, 60}))
            {
                state = PROFILE;
            }
            if(ButtonHit(Rectangle{720,560,216,60})){
                    hpUpgradeCount=0;
                    damageUpgradeCount=0;
                    maxHP=MAX_HP;
                    hp=MAX_HP;
                    playerDamage=GetPlayerArrowDamageWithBonuses(level,damageUpgradeCount);
                    if(checkpointAvailable&&checkpointHP>maxHP)checkpointHP=maxHP;
                                        if(checkpointAvailable){
                            checkpointHP=maxHP;
                            checkpointDamage=GetPlayerArrowDamage(checkpointLevel);}
                    SavePlayerUpgrades(hpUpgradeCount,damageUpgradeCount,levelUpPoints);}

        }

        // ====================================================
        // PROFILE (language)
        // ====================================================
        else if (state == PROFILE)
        {
            Rectangle nameBox = { 430, 127, 300, 46 };
#ifdef __ANDROID__
            if (ButtonHit(nameBox)) CallActivity("askName");
            if (ButtonHit(Rectangle{ 225, 105, 90, 105 })) CallActivity("pickPhoto");
#else
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                bool hit = CheckCollisionPointRec(GetUIMousePosition(), nameBox);
                if (hit && !gNameFocus)
                {
                    while (GetCharPressed() > 0) { }      // forget keys pressed earlier
                }
                gNameFocus = hit;
            }
            if (gNameFocus) UpdateNameInput();
#endif

            if (ButtonHit(Rectangle{222, 330, 216, 60}))
            {
                gLang = LANG_EN;
                SaveLanguage();
            }

            if (ButtonHit(Rectangle{562, 330, 216, 60}))
            {
                gLang = LANG_FA;
                SaveLanguage();
            }

            if (ButtonHit(Rectangle{392, 560, 216, 60}))
            {
                gNameFocus = false;
                state = SETTINGS;
            }
        }
        // ====================================================
        // PLAYING
        // ====================================================
        else if (state == PLAYING
#ifdef __ANDROID__
                 && !gPaused
#endif
                )
        {
            ReadDirectionInput(snake);
#ifdef __ANDROID__
            UpdateTouch(snake, level >= ENEMY_START_LEVEL, playerDamage);
#endif

            // Enemy snakes: spawning, moving, arrows. S shoots (from level 11).
            UpdateEnemySystem(GetFrameTime(), snake, level, hp, maxHP);

            // A Boss may have been defeated during UpdateEnemySystem and awarded a new damage title.
            playerDamage = GetPlayerArrowDamageWithBonuses(level, damageUpgradeCount);

            if (level >= ENEMY_START_LEVEL && IsKeyPressed(KEY_S)) FirePlayerArrow(snake, playerDamage);
            if (hp <= 0)   // killed by the enemy arrows
            {
                UpdateBestRecords(level, score, bestLevel, bestScore);
                state = GAME_OVER;
            }

            moveTimer += GetFrameTime();
            if (state == PLAYING && moveTimer >= MOVE_TIME)
            {
                moveTimer = 0.0f;

                bool gameOver = false;
                gPrevSnake = snake;
                MoveSnake(snake, level, gameOver);

                // Running into an enemy snake: you are blocked and lose HP.
                if (!gameOver && EnemyOccupiesCell(snake.x[0], snake.y[0]))
                {
                    int touchDamage = EnemyTouchDamageAt(snake.x[0], snake.y[0]);   // the snake you ran into
                    snake = gPrevSnake;
                    if (gTouchCooldown <= 0.0f)
                    {
                        HurtPlayer(hp, touchDamage, Vector2{ (float)(BOARD_X + snake.x[0] * CELL_SIZE), (float)(BOARD_Y + snake.y[0] * CELL_SIZE) });
                        gTouchCooldown = ENEMY_TOUCH_COOLDOWN;
                    }
                }

                if (gameOver)
                {
                    UpdateBestRecords(level, score, bestLevel, bestScore);
                    state = GAME_OVER;
                }
                else
                {
                    bool eatenMainFood = false;
                    int eatenValue = CollectFoodAt(snake, food, eatenMainFood);   // normal food or an enemy drop
                    if (eatenValue > 0)
                    {   PlaySound(eatSound);
                        score += eatenValue;
                        exp += eatenValue;
                        GrowSnake(snake);

                        int levelBefore = level;

                        // Continue processing EXP normally. Reaching a checkpoint only SAVES
                        // the four requested values; it does not reset or interrupt gameplay.
                        while (exp >= expRequired && level < 100)
                        {
                            exp -= expRequired;
                            level++;
                            expRequired = GetExpRequired(level);

                            // Level-based damage grows normally; purchased damage is permanent and added on top.
                            playerDamage = GetPlayerArrowDamageWithBonuses(level, damageUpgradeCount);

                            // Every Level Up grants 3 spendable upgrade points.
                            levelUpPoints += LEVEL_UP_POINTS_PER_LEVEL;
                            SavePlayerUpgrades(hpUpgradeCount, damageUpgradeCount, levelUpPoints);

                            // Restore a small amount of HP after each level up, up to upgraded max HP.
                            hp += HEAL_ON_LEVEL_UP;
                            if (hp > maxHP) hp = maxHP;

                            // Boss levels are 20, 30, 40, ...
                            if (level >= BOSS_START_LEVEL && level % BOSS_EVERY == 0)
                                QueueBoss(level);

                            // Save Score, Level, HP and Damage at 10, 20, 30, ...
                            // Do NOT break the EXP loop and do NOT reset the game here.
                            if (level % 10 == 0)
                            {
                                checkpointLevel = level;
                                checkpointScore = score;
                                checkpointHP = hp;
                                checkpointDamage = GetPlayerArrowDamage(level); // upgrade bonus is permanent and stored separately
                                checkpointAvailable = true;
                            }
                        }

                        UpdateBestRecords(level, score, bestLevel, bestScore);

                        if (level >= 100)
                        {
                            // Level 100 is the final victory; its checkpoint data
                            // has already been saved by the level-up loop.
                            state = VICTORIA;
                        }
                        else
                        {
                            // Keep the normal food/enemy transition logic unchanged.
                            if (eatenMainFood)
                            {
                                if (ShouldRespawnMainFood(level)) CreateFood(food, snake, level);
                                else food.expValue = 0;            // from level 11 only enemies drop food
                            }
                            if (level >= ENEMY_START_LEVEL && levelBefore < ENEMY_START_LEVEL)
                            {
                                food.expValue = 0;                 // the random food is removed...
                                OnEnemiesStart();                  // ...and the enemy snakes take its place
                            }
                        }
                    }
                }
            }
        }

        // ====================================================
        // GAME OVER
        // ====================================================
        else if (state == GAME_OVER)
        {
            if (ButtonHit(Rectangle{82, 420,216, 60 }))
            {
                if (checkpointAvailable)
                {
                    // Restore the last saved player values.
                    level = checkpointLevel;
                    score = checkpointScore;
                    hp = checkpointHP;
                    playerDamage = ApplyBossAchievementDamageBonus(checkpointDamage + damageUpgradeCount * DAMAGE_UPGRADE_AMOUNT);

                    // Start a fresh attempt at the saved checkpoint. Only the world state
                    // and EXP reset; Score, Level, HP and Damage remain at their saved values.
                    ResetWorldForCheckpointRestart(
                        snake,
                        food,
                        level,
                        exp,
                        moveTimer
                    );
                }
                else
                {
                    // No checkpoint yet: restart from the beginning.
                    ResetGame(snake, food, level, exp, score, moveTimer, hp, maxHP);
                    playerDamage = GetPlayerArrowDamageWithBonuses(level, damageUpgradeCount);
                }

                state = PLAYING;
            }

            if (ButtonHit(Rectangle{392, 420,216, 60 }))
            {
                state=MENU;
            }
            if(ButtonHit(Rectangle{702,420,216,60})){
                    break;}
        }

        // ====================================================
        // VICTORIA
        // ====================================================
        else if (state == VICTORIA)
        {
            if (ButtonHit(Rectangle{232, 430,216, 60 }))
            {
                checkpointAvailable = false;
                checkpointLevel = 1;
                checkpointScore = 0;
                checkpointHP = maxHP;
                checkpointDamage = GetPlayerArrowDamage(1);

                ResetGame(snake, food, level, exp, score, moveTimer, hp, maxHP);
                playerDamage = GetPlayerArrowDamageWithBonuses(level, damageUpgradeCount);
                state = PLAYING;
            }

            if (ButtonHit(Rectangle{552,430,216, 60}))
            {
                break;
            }
        }

        // ====================================================
        // DRAW
        // ====================================================
        BeginDrawing();
        ClearBackground(backgroundColor);
        // Scale every screen (menu, settings, profile, game and result screens)
        // together. The original layout coordinates remain unchanged.
        BeginMode2D(GetUICamera());

        if (state == MENU)
        {
            if (titleTexture.id != 0) DrawTexture(titleTexture,180, 10,WHITE);
            DrawButton(Tr(TXT_START), Rectangle{ 392,405, 216,50 });
            DrawButton(Tr(TXT_ABILITY),Rectangle{392,505,216,50});
            DrawButton(Tr(TXT_EXIT),Rectangle{392,605,216,50});
            DrawTexturePro(
                        settingsTexture,
                        Rectangle{0,0,
                            (float)settingsTexture.width,
                            (float)settingsTexture.height},
                        settingsButtonRect,
                        Vector2{0,0},
                        0.0f,
                        WHITE);
            int labelWidth=MeasureTextClean(Tr(TXT_SETTINGS),18);
            DrawTextClean(Tr(TXT_SETTINGS),
                     (int)(settingsButtonRect.x+settingsButtonRect.width/2-labelWidth/2),
                     (int)(settingsButtonRect.y+settingsButtonRect.height+4),
                     18,RAYWHITE);
        }
        else if(state==ABILITY){
                if(abilityFrameTexture.id!=0){DrawTexturePro(abilityFrameTexture,Rectangle{0,0,(float)abilityFrameTexture.width,(float)abilityFrameTexture.height},Rectangle{2,5,400,600},Vector2{0,0},0.0f,WHITE);}
                else{
                        Rectangle playerPanel={15,5,460,690};
                        DrawRectangleRec(playerPanel,Color{18,22,30,245});
                        DrawRectangleLinesEx(playerPanel,3.0f,Color{150,210,100,255});}
                        DrawTextCentered("player status",195,112,22,YELLOW);
            DrawTextClean("NAME=",90,155,22,YELLOW);
            DrawNameText(175,155,22,RAYWHITE,125);
            DrawTextClean(TextFormat("LVL=%d",level),90,205,22,RAYWHITE);
            // If the player has already lost, show a clean full-health value in this menu only.
            int displayedHP =hp;
            if(displayedHP <= 0||displayedHP>maxHP){
                    displayedHP=maxHP;}
            DrawTextClean(TextFormat("HP=%d/%d", displayedHP, maxHP),90,250,22, RAYWHITE);
            DrawRectangleRec(hpUpgradeButtonRect, (levelUpPoints>0)?Color{35,65,35,255}:Color{35,35,35,200});
            DrawRectangleLinesEx(hpUpgradeButtonRect, 2.0f,
                                 (levelUpPoints > 0) ? Color{150,210,100,255} : GRAY);
            DrawTextCentered("+", (int)(hpUpgradeButtonRect.x + hpUpgradeButtonRect.width / 2),
                             (int)hpUpgradeButtonRect.y + 3, 24,
                             (levelUpPoints > 0) ? YELLOW : GRAY);

            DrawTextClean(TextFormat("DAMAGE=%d", playerDamage),90,300,22, RAYWHITE);
            DrawRectangleRec(damageUpgradeButtonRect,
                          (levelUpPoints > 0) ? Color{35,65,35,255} : Color{35,35,35,200});
            DrawRectangleLinesEx(damageUpgradeButtonRect, 2.0f,
                                 (levelUpPoints > 0) ? Color{150,210,100,255} : GRAY);
            DrawTextCentered("+", (int)(damageUpgradeButtonRect.x + damageUpgradeButtonRect.width / 2),
                             (int)damageUpgradeButtonRect.y + 3, 24,
                             (levelUpPoints > 0) ? YELLOW : GRAY);

            DrawTextClean(TextFormat("SCORE LEVEL UP=%d", levelUpPoints),
                          90, 355, 18, YELLOW);
            DrawLine(90, 395, 300, 395, Color{150,210,100,255});
            DrawTextCentered("Achievement Titles", 195, 425, 20, YELLOW);
            DrawBossAchievementTitles();
            DrawElementCards(levelUpPoints);   // fire / ice / poison snakes (locked)
            DrawButton(Tr(TXT_BACK), Rectangle{392,585,216,60});
        }

        else if (state == SETTINGS)
        {
            DrawTextCentered(Tr(TXT_SETTING_TITLE), 500, 60, 45, RAYWHITE);

            DrawTextClean(Tr(TXT_SNAKE_COLOR), 70, 145, 24, RAYWHITE);
            if (ColorButton(Tr(TXT_GREEN), GREEN, Rectangle{ 70, 185, 66, 40 }, snakeColor, gSkin == SKIN_CLASSIC || gSkinArt)) OnSnakeColorPicked(snakeColor);
            if (ColorButton(Tr(TXT_RED), RED, Rectangle{ 146, 185, 66, 40 }, snakeColor, gSkin == SKIN_CLASSIC || gSkinArt)) OnSnakeColorPicked(snakeColor);
            if (ColorButton(Tr(TXT_BLUE), BLUE, Rectangle{ 222, 185, 66, 40 }, snakeColor, gSkin == SKIN_CLASSIC || gSkinArt)) OnSnakeColorPicked(snakeColor);
            if (ColorButton(Tr(TXT_YELLOW), YELLOW, Rectangle{ 298, 185, 66, 40 }, snakeColor, gSkin == SKIN_CLASSIC || gSkinArt)) OnSnakeColorPicked(snakeColor);
            if (ColorButton(Tr(TXT_PURPLE), PURPLE, Rectangle{ 374, 185, 66, 40 }, snakeColor, gSkin == SKIN_CLASSIC || gSkinArt)) OnSnakeColorPicked(snakeColor);
            if (ColorButton(Tr(TXT_ICE), MakeColor(70, 190, 255), Rectangle{ 450, 185, 66, 40 }, snakeColor, gSkin == SKIN_CLASSIC || gSkinArt)) OnSnakeColorPicked(snakeColor);
            DrawSkinSwatch(Rectangle{ 526, 185, 66, 40 }, Tr(TXT_SKIN));

            DrawTextClean(Tr(TXT_FOOD_COLOR), 70, 270, 24, RAYWHITE);
            ColorButton(Tr(TXT_RED), RED, Rectangle{ 70, 310, 80, 40 }, foodColor);
            ColorButton(Tr(TXT_YELLOW), YELLOW, Rectangle{ 170, 310, 80, 40 }, foodColor);
            ColorButton(Tr(TXT_BLUE), BLUE, Rectangle{ 270, 310, 80, 40 }, foodColor);
            ColorButton(Tr(TXT_WHITE), WHITE, Rectangle{ 370, 310, 80, 40 }, foodColor);
            ColorButton(Tr(TXT_PURPLE), PURPLE, Rectangle{ 470, 310, 80, 40 }, foodColor);

            DrawTextClean(Tr(TXT_BG_COLOR), 70, 395, 24, RAYWHITE);
            ColorButton(Tr(TXT_BLACK), BLACK, Rectangle{ 70, 435, 80, 40 }, backgroundColor);
            ColorButton(Tr(TXT_GRAY), GRAY, Rectangle{ 170, 435, 80, 40 }, backgroundColor);
            ColorButton(Tr(TXT_DARK_BLUE), MakeColor(15, 35, 70), Rectangle{ 270, 435, 100, 40 }, backgroundColor);
            ColorButton(Tr(TXT_DARK_GREEN), MakeColor(15, 55, 25), Rectangle{ 390, 435, 105, 40 }, backgroundColor);

            // This preview uses the exact selected snakeColor and loops continuously.
            DrawSnakePreview(
                Rectangle{ 610, 135, 330, 285 },
                snakeColor,
                previewAnimationTime
            );
            if(settingsTexture.id!=0){
                    DrawTexturePro(settingsTexture,
                                   Rectangle{0,0,(float)settingsTexture.width,(float)settingsTexture.height},
                                   Rectangle{720,440,110,110},
                                   Vector2{0,0},
                                   0.0f,
                                   WHITE);}
            DrawButton(Tr(TXT_PROFILE), Rectangle{ 82, 560, 216, 60 });
            DrawButton(Tr(TXT_BACK), Rectangle{ 392, 560,216, 60 });
            DrawButton("RESET",Rectangle{702,560,216,60});
        }
        else if (state == PROFILE)
        {
            DrawTextCentered(Tr(TXT_PROFILE), 500, 60, 45, RAYWHITE);

            // photo place + name box
            DrawAvatar(Vector2{ 270, 150 }, 40.0f);
            DrawTextCentered(Tr(TXT_PHOTO_HINT), 270, 198, 14, GRAY);
            DrawTextClean(Tr(TXT_NAME), 335, 138, 24, YELLOW);
            DrawNameBox(Rectangle{ 430, 127, 300, 46 }, gNameFocus);

            DrawTextCentered(Tr(TXT_LANGUAGE), 500, 238, 30, YELLOW);

            // Language names are always shown in their own language/font.
            DrawButton("ENGLISH", Rectangle{222, 330, 216, 60}, 0);
            DrawButton(FA_LANGUAGE_NAME, Rectangle{562, 330, 216, 60}, 1);

            Rectangle selected = (gLang == LANG_EN) ? Rectangle{222, 330, 216, 60}
                                                    : Rectangle{562, 330, 216, 60};
            DrawRectangleLinesEx(selected, 3.0f, Color{190, 255, 90, 255});

            DrawButton(Tr(TXT_BACK), Rectangle{392, 560, 216, 60});
        }
        else if (state == PLAYING)
        {
            DrawGameInfo(level, exp, expRequired, score, hp, maxHP);
            DrawOuterWalls(level);
            if (food.expValue > 0) DrawFood(food, foodColor);
            for (int i = 0; i < gDropCount; i++) DrawFood(gDrops[i], foodColor);   // food dropped by killed enemies
            gMoveT = moveTimer / MOVE_TIME;
            DrawEnemies(level);
            DrawSnake(snake, snakeColor);
            DrawArrows();
            DrawEnemyEffects();
            DrawBossBar();

            DrawTextClean(Tr(TXT_ARROW_KEYS), 50, 650, 18, GRAY);
            if (level >= ENEMY_START_LEVEL) DrawTextClean(Tr(TXT_SHOOT_HINT), 50, 672, 18, GRAY);
        }
        else if (state == GAME_OVER)
        {
            DrawTextCentered(Tr(TXT_GAME_OVER), 500, 120, 55, RED);
            DrawTextCentered(TextFormat(Tr(TXT_LEVEL), level), 500, 220, 28, RAYWHITE);
            DrawTextCentered(TextFormat(Tr(TXT_SCORE), score), 500, 260, 28, RAYWHITE);
            DrawTextCentered(TextFormat(Tr(TXT_BEST_LEVEL), bestLevel), 500, 300, 22, YELLOW);
            DrawTextCentered(TextFormat(Tr(TXT_BEST_SCORE), bestScore), 500, 335, 22, YELLOW);
            DrawButton(Tr(TXT_PLAY_AGAIN), Rectangle{82, 420,216, 60 });
            DrawButton(Tr(TXT_MENU),Rectangle{392,420,216,60});
            DrawButton(Tr(TXT_EXIT), Rectangle{702,420,216,60});
        }
        else if (state == VICTORIA)
        {
            DrawTextCentered(Tr(TXT_VICTORIA), 500, 100, 55, GREEN);
            DrawTextCentered(Tr(TXT_REACHED_100), 500, 175, 30, RAYWHITE);
            DrawTextCentered(TextFormat(Tr(TXT_LEVEL), level), 500, 240, 28, RAYWHITE);
            DrawTextCentered(TextFormat(Tr(TXT_SCORE), score), 500, 280, 28, RAYWHITE);
            DrawTextCentered(TextFormat(Tr(TXT_BEST_LEVEL), bestLevel), 500, 320, 22, YELLOW);
            DrawTextCentered(TextFormat(Tr(TXT_BEST_SCORE), bestScore), 500, 355, 22, YELLOW);
            DrawButton(Tr(TXT_PLAY_AGAIN), Rectangle{232, 430,216, 60 });
            DrawButton(Tr(TXT_EXIT), Rectangle{552,430,216, 60});
        }

        EndMode2D();
#ifdef __ANDROID__
        if (state == PLAYING) DrawTouchControls(level >= ENEMY_START_LEVEL);
#endif
        EndDrawing();
    }
    UnloadTexture(settingsTexture);
    if(abilityFrameTexture.id!=0)
        UnloadTexture(abilityFrameTexture);
    UnloadTexture(titleTexture);
    UnloadTexture(gButtonFrame);
    UnloadFont(gFont);
    UnloadFont(gFontFa);
    if (gAvatarLoaded) UnloadTexture(gAvatarTex);
    UnloadTexture(gSkinHeadTex);
    UnloadTexture(gSkinBodyTex);
    UnloadTexture(gSkinFlameTex);
    UnloadTexture(gSkinGlowTex);
    UnloadElementSkins();
    UnloadEnemySkins();
    for (int k = 0; k < 4; k++) UnloadImage(gSkinImg[k]);
    UnloadSound(eatSound);
#ifdef __ANDROID__
    CallActivity("quit");
#endif
    CloseWindow();
    return 0;
}
