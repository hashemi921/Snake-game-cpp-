// Android touch controls, pause, and bridge to MainActivity (name dialog / photo picker)
#include <android_native_app_glue.h>
#include <android/native_activity.h>
#include <unistd.h>
extern "C" struct android_app* GetAndroidApp(void);

bool gPaused = false;

void CallActivity(const char* method)
{
    ANativeActivity* a = GetAndroidApp()->activity;
    JNIEnv* env = nullptr;
    a->vm->AttachCurrentThread(&env, nullptr);
    jclass cls = env->GetObjectClass(a->clazz);
    jmethodID id = env->GetMethodID(cls, method, "()V");
    if (id) env->CallVoidMethod(a->clazz, id);
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls);
    a->vm->DetachCurrentThread();
}

// Results written by the Java side are picked up here
void PollActivityResults()
{
    if (FileExists("name_input.txt"))
    {
        char* text = LoadFileText("name_input.txt");
        if (text)
        {
            int cps[128];
            int n = DecodeUtf8(text, cps, 128);
            gNameLen = 0;
            for (int i = 0; i < n && gNameLen < NAME_MAX_CHARS; i++)
            {
                int cp = NormalizeNameChar(cps[i]);
                if (cp != 0) gNameCp[gNameLen++] = cp;
            }
            UnloadFileText(text);
            SaveProfile();
        }
        std::remove("name_input.txt");
    }
    if (FileExists("picked.png"))
    {
        LoadAvatarFromFile("picked.png");
        std::remove("picked.png");
    }
}

void SetDirection(Snake& s, int dx, int dy)
{
    if ((dx != 0 && lastDx == -dx) || (dy != 0 && lastDy == -dy)) return;   // no U-turn
    s.dx = dx; s.dy = dy;
}

float PadRadius()     { return GetScreenHeight() * 0.19f; }
float SideBar()       { return GetUIOffset().x; }
Vector2 PadCenter()   { float r = PadRadius(); return { std::fmax(SideBar() * 0.5f, r * 1.1f), GetScreenHeight() * 0.68f }; }
Vector2 ShootCenter() { Vector2 p = PadCenter(); return { GetScreenWidth() - p.x, p.y }; }
Vector2 PauseCenter() { float h = (float)GetScreenHeight(); return { GetScreenWidth() - h * 0.09f, h * 0.09f }; }

// D-pad (hold and slide), swipe anywhere else, shoot button, pause button
void UpdateTouch(Snake& snake, bool canShoot, int damage)
{
    static int prevIds[10], prevCount = 0, swipeId = -1;
    static Vector2 swipeStart;
    const float h = (float)GetScreenHeight(), r = PadRadius();
    int ids[10], count = GetTouchPointCount();
    if (count > 10) count = 10;
    bool swipeAlive = false;

    for (int i = 0; i < count; i++)
    {
        ids[i] = GetTouchPointId(i);
        Vector2 p = GetTouchPosition(i);
        bool isNew = true;
        for (int k = 0; k < prevCount; k++) if (prevIds[k] == ids[i]) isNew = false;

        if (isNew && CheckCollisionPointCircle(p, PauseCenter(), h * 0.08f)) { gPaused = true; continue; }
        if (canShoot && CheckCollisionPointCircle(p, ShootCenter(), r * 0.8f))
        {
            if (isNew) FirePlayerArrow(snake, damage);
            continue;
        }
        Vector2 c = PadCenter();
        if (ids[i] != swipeId && CheckCollisionPointCircle(p, c, r * 1.2f))
        {
            float x = p.x - c.x, y = p.y - c.y;
            if (std::fabs(x) + std::fabs(y) > r * 0.2f)
            {
                if (std::fabs(x) > std::fabs(y)) SetDirection(snake, x > 0 ? 1 : -1, 0);
                else SetDirection(snake, 0, y > 0 ? 1 : -1);
            }
            continue;
        }
        if (isNew) { swipeId = ids[i]; swipeStart = p; }
        if (ids[i] == swipeId)
        {
            swipeAlive = true;
            float x = p.x - swipeStart.x, y = p.y - swipeStart.y;
            if (std::fmax(std::fabs(x), std::fabs(y)) > h * 0.04f)
            {
                if (std::fabs(x) > std::fabs(y)) SetDirection(snake, x > 0 ? 1 : -1, 0);
                else SetDirection(snake, 0, y > 0 ? 1 : -1);
                swipeStart = p;
            }
        }
    }
    if (!swipeAlive) swipeId = -1;
    prevCount = count;
    for (int i = 0; i < count; i++) prevIds[i] = ids[i];
}

void DrawTouchControls(bool canShoot)
{
    const float r = PadRadius(), h = (float)GetScreenHeight();
    const Color base = { 255, 255, 255, 35 }, mark = { 190, 255, 90, 170 };
    Vector2 c = PadCenter(), s = ShootCenter(), q = PauseCenter();
    DrawCircleV(c, r, base);
    const float a = r * 0.65f, t = r * 0.18f;
    DrawTriangle({ c.x, c.y - a - t }, { c.x - t, c.y - a + t }, { c.x + t, c.y - a + t }, mark);
    DrawTriangle({ c.x - t, c.y + a - t }, { c.x, c.y + a + t }, { c.x + t, c.y + a - t }, mark);
    DrawTriangle({ c.x - a - t, c.y }, { c.x - a + t, c.y + t }, { c.x - a + t, c.y - t }, mark);
    DrawTriangle({ c.x + a - t, c.y - t }, { c.x + a - t, c.y + t }, { c.x + a + t, c.y }, mark);
    if (canShoot)
    {
        DrawCircleV(s, r * 0.6f, Color{ 255, 90, 60, 110 });
        DrawCircleLines((int)s.x, (int)s.y, r * 0.6f, mark);
        DrawCircleV(s, r * 0.15f, mark);
    }
    DrawCircleV(q, h * 0.06f, base);
    DrawRectangle((int)(q.x - h * 0.022f), (int)(q.y - h * 0.028f), (int)(h * 0.014f), (int)(h * 0.056f), mark);
    DrawRectangle((int)(q.x + h * 0.008f), (int)(q.y - h * 0.028f), (int)(h * 0.014f), (int)(h * 0.056f), mark);
    if (gPaused)
    {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{ 0, 0, 0, 150 });
        const char* msg = "PAUSED - TAP TO CONTINUE";
        int size = (int)(h * 0.06f);
        DrawText(msg, (GetScreenWidth() - MeasureText(msg, size)) / 2, (int)(h * 0.47f), size, RAYWHITE);
    }
}
