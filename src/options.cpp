/* The options window: what the port itself can be told, over the game's picture. F1 opens and closes it. The game's own options
 * (its controller types, music and effects volume, brightness) stay where they were, on Esc.
 *
 * Drawn with Dear ImGui (third_party/imgui, MIT) in the colours of the game's own pause screen, with the graphics card or through
 * SDL's renderer. What is chosen holds at once and is kept in settings.txt and controls.txt.
 */
#ifdef HAVE_SDL2
#define SDL_MAIN_HANDLED
#include "options.h"
#include "controller.h"
#include "display.h"
#include "improve.h"
#include "keys.h"
#include "lobby.h"
#include "pad_bits.h"
#include "quicksave.h"
#include "settings.h"
#include "thirdperson.h"
#include "voice.h"

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#include "roboto_latin.h"


namespace {
SDL_Window *window;
SDL_Renderer *renderer;
bool ready, is_open, choose_online;        // choose_online: the page "Online" is to be the one that is up, once
float font_px;                  /* the size the letters were made for */
Uint32 started;                 /* the first seconds say which key opens it */
int asking = -1, instead = -1;  /* the action that waits for a key, and the key it replaces (-1: one more) */
int asking_pad = -1;            /* what waits for a button of the controller */
bool ask_soon;                  /* open the "press a key" box */

const ImVec4 kText(.84f, .86f, .92f, 1), kDim(.55f, .58f, .68f, 1), kGreen(.30f, .92f, .38f, 1), kBlue(.33f, .42f, .88f, 1);

void set_open(bool on);

void colours() {
    ImGuiStyle &s = ImGui::GetStyle();
    s = ImGuiStyle();
    ImGui::StyleColorsDark(&s);
    s.WindowRounding = 6;
    s.WindowBorderSize = 2;
    s.FrameRounding = s.GrabRounding = s.PopupRounding = s.TabRounding = 3;
    s.WindowPadding = ImVec2(18, 14);
    s.FramePadding = ImVec2(9, 4);
    s.ItemSpacing = ImVec2(10, 7);
    s.ScrollbarSize = 13;
    s.WindowTitleAlign = ImVec2(.5f, .5f);
    ImVec4 *c = s.Colors;
    const auto blue = [](float a) { return ImVec4(kBlue.x, kBlue.y, kBlue.z, a); };
    c[ImGuiCol_Text] = kText;
    c[ImGuiCol_TextDisabled] = kDim;
    c[ImGuiCol_WindowBg] = ImVec4(.03f, .05f, .12f, .95f);
    c[ImGuiCol_PopupBg] = ImVec4(.04f, .06f, .15f, .98f);
    c[ImGuiCol_Border] = blue(1);
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = ImVec4(.09f, .12f, .32f, 1);
    c[ImGuiCol_FrameBg] = c[ImGuiCol_Button] = ImVec4(.12f, .16f, .36f, 1);
    c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_ButtonHovered] = ImVec4(.20f, .27f, .58f, 1);
    c[ImGuiCol_FrameBgActive] = c[ImGuiCol_ButtonActive] = blue(1);
    c[ImGuiCol_Tab] = ImVec4(.08f, .11f, .27f, 1);
    c[ImGuiCol_TabHovered] = ImVec4(.24f, .32f, .68f, 1);
    c[ImGuiCol_TabSelected] = ImVec4(.18f, .24f, .54f, 1);
    c[ImGuiCol_TabSelectedOverline] = kGreen;
    c[ImGuiCol_CheckMark] = kGreen;
    c[ImGuiCol_SliderGrab] = ImVec4(.16f, .55f, .26f, 1);      /* (the number is written over it) */
    c[ImGuiCol_SliderGrabActive] = ImVec4(.20f, .68f, .32f, 1);
    c[ImGuiCol_Separator] = blue(.5f);
    c[ImGuiCol_NavHighlight] = kGreen;
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, .55f);
}

/* Letters for the window's size: made again when it changes much. */
void fit(bool gl) {
    int w, h, dw, dh;
    SDL_GetWindowSize(window, &w, &h);
    if (gl) SDL_GL_GetDrawableSize(window, &dw, &dh);
    else SDL_GetRendererOutputSize(renderer, &dw, &dh);
    if (w < 1 || h < 1 || dh < 1) return;
    const float dense = static_cast<float>(dh) / static_cast<float>(h);
    const float want = std::floor(std::clamp(static_cast<float>(std::min(dh, dw * 3 / 4)) / 42.0f, 13.0f, 60.0f));
    ImGuiIO &io = ImGui::GetIO();
    if (font_px > 0 && std::fabs(want - font_px) < 1.5f) return;
    font_px = want;
    io.Fonts->Clear();
    static const ImWchar range[] = {0x20, 0x17F, 0x2013, 0x2026, 0};
    io.Fonts->AddFontFromMemoryCompressedTTF(roboto_latin_compressed_data, static_cast<int>(roboto_latin_compressed_size), want, nullptr, range);
    io.FontGlobalScale = 1.0f / dense;
    if (gl) {
        ImGui_ImplOpenGL3_DestroyFontsTexture();
        ImGui_ImplOpenGL3_CreateFontsTexture();
    } else {
        ImGui_ImplSDLRenderer2_DestroyFontsTexture();
        ImGui_ImplSDLRenderer2_CreateFontsTexture();
    }
    colours();
    ImGui::GetStyle().ScaleAllSizes(want / dense / 18.0f);
}

void note(const char *s) {
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::TextWrapped("%s", s);
    ImGui::PopStyleColor();
}

void heading(const char *s) {
    ImGui::Dummy(ImVec2(0, ImGui::GetFontSize() * .25f));
    ImGui::TextColored(kGreen, "%s", s);
    ImGui::Separator();
}

void picture() {
    bool changed = false;
    heading("Drawn by");
    if (!display_has_gpu()) {
        note("The graphics card isn't used in this run (game-log.txt says why): the software renderer draws.");
    } else {
        int soft = display_is_software();
        if (ImGui::RadioButton("Graphics card", &soft, 0)) changed = true;
        ImGui::SameLine();
        if (ImGui::RadioButton("Software (the processor, original resolution)", &soft, 1)) changed = true;
        if (changed) {
            settings.software = soft;
            display_set_software(soft);
        }
    }
    heading("Resolution");
    ImGui::BeginDisabled(display_is_software() || !display_has_gpu());
    char name[64];
    const int most = display_max_resolution(), now = display_resolution();
    snprintf(name, sizeof name, "As sharp as the window (now %d x %d)", 512 * display_scale(), 448 * display_scale());
    int pick = -1;
    if (ImGui::RadioButton(now == 0 ? name : "As sharp as the window", now == 0)) pick = 0;
    if (ImGui::RadioButton("The PS2's (512 x 448)", now == 1)) pick = 1;
    for (int i = 2; i <= std::min(most, 8); i++) {
        snprintf(name, sizeof name, "%d x", i);
        if (i > 2) ImGui::SameLine();
        if (ImGui::RadioButton(name, now == i)) pick = i;
    }
    if (pick >= 0) {
        settings.resolution = pick;
        display_set_resolution(pick);
        changed = true;
    }
    ImGui::EndDisabled();
    heading("Window");
    bool full = display_fullscreen() != 0;
    if (ImGui::Checkbox("Full screen", &full)) {
        settings.fullscreen = full;
        display_set_fullscreen(full);
        changed = true;
    }
    heading("Text");
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * .5f);
    ImGui::SliderInt("Messages and subtitles", &settings.text_size, 100, 150, "%d %%", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::IsItemDeactivatedAfterEdit()) changed = true;
    note("Lines too long for that are made as big as fits. Whether there are subtitles is in the game's own options (Esc).");
    ImGui::Dummy(ImVec2(0, ImGui::GetFontSize() * .4f));
    note("While playing: F9 changes the renderer, F10 the resolution, F11 full screen. F12 saves what is on screen for a report. "
         "Brightness is in the game's own options (Esc).");
    if (changed) settings_save();
}

/* What the port does better than the original. All of it is on at the start. */
void improved() {
    heading("All at once");
    bool original = settings.original != 0;
    if (ImGui::Checkbox("Original game", &original)) {
        settings.original = original;
        settings_save();
    }
    note("The game as it is on the disc: everything below is off while this is on. Your choices are kept.");
    heading("Improvements");
    ImGui::BeginDisabled(original);
    for (int i = 0; i < PC_IMPROVEMENTS; i++) {
        const Improvement &m = improvements[i];
        bool on = settings.improve[i] != 0 && !original;
        ImGui::PushID(i);
        if (ImGui::Checkbox(m.name, &on)) {
            settings.improve[i] = on;
            settings_save();
        }
        ImGui::Indent(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x);
        note(m.what);
        if (m.online == IMPROVE_OFFLINE) note("Off by itself when you play online.");
        ImGui::Unindent(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::PopID();
    }
    ImGui::EndDisabled();
}

/* A line at the top of the picture for a few seconds: what F5 and F8 did. */
char said[120];
Uint32 said_until;
void say(const char *s) {
    snprintf(said, sizeof said, "%s", s);
    said_until = SDL_GetTicks() + 2500;
}

const char *quick_name(const QuickInfo &q, char *out, size_t n) {
    static const char *const scenarios[] = {"Outbreak", "Below freezing point", "The hive", "Hellfire", "Decisions, decisions"};
    static const char *const people[] = {"Kevin", "Mark", "Jim", "George", "David", "Alyssa", "Yoko", "Cindy"};
    static const char *const hard[] = {"Easy", "Normal", "Hard", "Very hard"};
    const auto of = [](const char *const *list, int count, int i) { return i >= 0 && i < count ? list[i] : "?"; };
    snprintf(out, n, "%s, %s, %s, %d:%02d played", of(scenarios, 5, q.scenario), of(people, 8, q.character), of(hard, 4, q.difficulty), q.minutes, q.seconds);
    return out;
}

struct Colour { const char *name; ImVec4 c; };
const Colour kCross[] = {{"white", {.95f, .95f, .95f, 1}}, {"green", {.35f, 1, .4f, 1}}, {"red", {1, .3f, .25f, 1}}, {"yellow", {1, .9f, .3f, 1}}, {"blue", {.45f, .7f, 1, 1}}};
constexpr int kOwn = 5;         // the colour that the player mixes himself

ImVec4 cross_colour(int i) {
    if (i != kOwn) return kCross[std::clamp(i, 0, 4)].c;
    const int c = settings.crosshair_own;
    return ImVec4(static_cast<float>(c >> 16 & 255) / 255, static_cast<float>(c >> 8 & 255) / 255, static_cast<float>(c & 255) / 255, 1);
}

void draw_crosshair(ImDrawList *to, ImVec2 at, float high) {
    const float unit = high / 960 * static_cast<float>(settings.crosshair_size) / 100, see = static_cast<float>(settings.crosshair_see) / 100;
    ImVec4 c = cross_colour(settings.crosshair_colour);
    c.w = see;
    const ImU32 dark = ImGui::GetColorU32(ImVec4(0, 0, 0, .8f * see)), colour = ImGui::GetColorU32(c);
    const int kind = settings.crosshair;
    if (kind == 2 || kind == 4) {
        static const float way[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int pass = 0; pass < 2; pass++)
            for (const auto &w : way) {
                const float a = (pass ? 7 : 6) * unit, b = (pass ? 17 : 18) * unit;
                to->AddLine(ImVec2(at.x + w[0] * a, at.y + w[1] * a), ImVec2(at.x + w[0] * b, at.y + w[1] * b), pass ? colour : dark, (pass ? 2 : 4) * unit);
            }
    }
    if (kind == 3 || kind == 5) {
        to->AddCircle(at, 14 * unit, dark, 48, 4 * unit);
        to->AddCircle(at, 14 * unit, colour, 48, 2 * unit);
    }
    if (kind == 1 || kind >= 4) {
        const float r = kind == 1 ? 3.0f : 2.0f;
        to->AddCircleFilled(at, (r + 1.6f) * unit, dark, 20);
        to->AddCircleFilled(at, r * unit, colour, 20);
    }
}

// --- The page "Camera". While a scenario is played in third person it stands beside the game's picture, which goes on showing the camera.
bool live, live_wanted = true;          // now; and the player didn't ask for all pages
bool as_aiming;                         // it shows how it is when he aims
Uint32 live_until;                      // third person was just switched on here: the game goes on for a moment, to show it

// What "Back to normal" sets: not whether the camera is on.
int Settings::*const kCamera[] = {&Settings::camera_mouse, &Settings::camera_stick, &Settings::camera_invert, &Settings::camera_back, &Settings::camera_height,
    &Settings::camera_side, &Settings::camera_left, &Settings::camera_zoom, &Settings::camera_lens, &Settings::crosshair, &Settings::crosshair_size,
    &Settings::crosshair_colour, &Settings::crosshair_own, &Settings::crosshair_see};

// The next choice beside the last one, if there is room for it.
void beside(const char *label) {
    const float need = ImGui::CalcTextSize(label).x + ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x, gap = ImGui::GetStyle().ItemSpacing.x;
    if (ImGui::GetItemRectMax().x + gap + need < ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x) ImGui::SameLine();
}

void camera() {
    bool changed = false;
    static Settings before;             // as it was before "Back to normal"
    static bool undo;
    if (!live) {
        heading("Third person");
        note("The camera behind your character's shoulder instead of the original's fixed ones; you walk where it looks and aim with a crosshair. "
             "Films, cutscenes and close-ups keep the game's own cameras. Off at the start: the game was made for the fixed ones.");
    }
    ImGui::BeginDisabled(!camera3_can());
    bool on = settings.third_person != 0 && camera3_can();
    if (ImGui::Checkbox("Third person", &on)) {
        camera3_toggle();
        live_wanted = true;
        if (on) live_until = SDL_GetTicks() + 400;
    }
    ImGui::EndDisabled();
    int list[2];
    const char *what, *group;
    for (int a = 0; a < keys_actions(); a++)
        if (!strcmp(keys_action(a, &what, &group), "camera") && keys_of(a, list, 1)) {
            ImGui::SameLine();
            ImGui::TextDisabled("(%s changes it while you play)", keys_key_name(list[0]));
        }
    if (live) {
        ImGui::Checkbox("Show it as when aiming", &as_aiming);
    } else if (camera3_can_preview()) {
        if (ImGui::Button("Beside the game's picture")) live_wanted = true;
        ImGui::SameLine();
        note("shows what you change at once.");
    } else {
        note("While you play a scenario in third person, this page stands beside the picture and shows what you change at once.");
    }
    // a slider; the number as it is shown is made of its own value (across: how wide the lens sees on a 16:9 screen)
    const auto slide = [&](const char *name, int *v, int from, int to, const char *as = "%d %%") {
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * .5f);
        ImGui::SliderInt(name, v, from, to, as, ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::IsItemDeactivatedAfterEdit()) changed = true;
        return ImGui::IsItemActive();
    };
    heading("Place");
    slide("Distance", &settings.camera_back, 60, 150);
    slide("Height", &settings.camera_height, -60, 60, settings.camera_height ? "%+d cm" : "0 cm");
    slide("To the side", &settings.camera_side, 0, 200);
    if (ImGui::RadioButton("Right shoulder", settings.camera_left == 0)) settings.camera_left = 0, changed = true;
    beside("Left shoulder");
    if (ImGui::RadioButton("Left shoulder", settings.camera_left == 1)) settings.camera_left = 1, changed = true;
    if (slide("Zoom while aiming", &settings.camera_zoom, 0, 140)) as_aiming = true;
    char across[24];
    snprintf(across, sizeof across, "%.0f\xC2\xB0", 2 * std::atan(std::tan(static_cast<double>(settings.camera_lens) * 3.14159265 / 360) * 16 / 9) * 180 / 3.14159265);
    slide("Field of view", &settings.camera_lens, 40, 75, across);
    note("Field of view: how much you see from left to right on a 16:9 screen. Where there is too little room, the camera still comes nearer or changes the shoulder.");
    heading("Turning");
    slide("Mouse", &settings.camera_mouse, 10, 400);
    slide("Right stick", &settings.camera_stick, 10, 300);
    bool down = settings.camera_invert != 0;
    if (ImGui::Checkbox("Up looks down", &down)) settings.camera_invert = down, changed = true;
    if (!live) note("With a controller the four calls (Go! Come on! Help! Thanks!) are on the d-pad meanwhile.");
    heading("Crosshair");
    static const struct { const char *name; int kind; } kinds[] = {{"None", 0}, {"Dot", 1}, {"Cross", 2}, {"Cross and dot", 4}, {"Circle", 3}, {"Circle and dot", 5}};
    const int was[] = {settings.crosshair, settings.crosshair_colour, settings.crosshair_own, settings.crosshair_size, settings.crosshair_see};
    for (const auto &k : kinds) {
        if (k.kind) beside(k.name);
        if (ImGui::RadioButton(k.name, settings.crosshair == k.kind)) settings.crosshair = k.kind, changed = true;
    }
    ImGui::BeginDisabled(!settings.crosshair);
    slide("Size", &settings.crosshair_size, 50, 300);
    slide("Opacity", &settings.crosshair_see, 20, 100);
    for (int i = 0; i <= kOwn; i++) {
        const char *name = i == kOwn ? "your own" : kCross[i].name;
        if (i) beside(name);
        ImGui::PushStyleColor(ImGuiCol_Text, cross_colour(i));
        if (ImGui::RadioButton(name, settings.crosshair_colour == i)) settings.crosshair_colour = i, changed = true;
        ImGui::PopStyleColor();
    }
    if (settings.crosshair_colour == kOwn) {
        const ImVec4 c = cross_colour(kOwn);
        float rgb[3] = {c.x, c.y, c.z};
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * .6f);
        if (ImGui::ColorEdit3("Colour", rgb, ImGuiColorEditFlags_NoOptions)) {
            int v = 0;
            for (float x : rgb) v = v << 8 | static_cast<int>(std::clamp(x, 0.0f, 1.0f) * 255 + .5f);
            settings.crosshair_own = v;
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) changed = true;
    }
    note("Aiming with the mouse, a gun hits only what the crosshair is on (shotguns still spread). With a controller, the original's help with aiming stays.");
    if (settings.crosshair) {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float unit = ImGui::GetIO().DisplaySize.y / 960 * static_cast<float>(settings.crosshair_size) / 100, h = std::max(ImGui::GetFontSize() * 2.6f, 42 * unit);
        ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + h * 1.6f, p.y + h), ImGui::GetColorU32(ImVec4(.10f, .10f, .09f, 1)));
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p.x + h * 1.6f, p.y), ImVec2(p.x + h * 3.2f, p.y + h), ImGui::GetColorU32(ImVec4(.62f, .60f, .55f, 1)));
        for (int i = 0; i < 2; i++) draw_crosshair(ImGui::GetWindowDrawList(), ImVec2(p.x + h * (.8f + 1.6f * static_cast<float>(i)), p.y + h * .5f), ImGui::GetIO().DisplaySize.y);
        ImGui::Dummy(ImVec2(h * 3.2f, h));
    }
    ImGui::EndDisabled();
    const int is[] = {settings.crosshair, settings.crosshair_colour, settings.crosshair_own, settings.crosshair_size, settings.crosshair_see};
    if (live && memcmp(was, is, sizeof was)) as_aiming = true;
    heading("Start again");
    if (ImGui::Button("Back to normal")) {
        before = settings;
        for (auto m : kCamera) settings.*m = settings_normal.*m;
        undo = changed = true;
    } else if (changed) {
        undo = false;
    }
    if (undo) {
        ImGui::SameLine();
        if (ImGui::Button("Undo")) {
            for (auto m : kCamera) settings.*m = before.*m;
            undo = false, changed = true;
        }
    }
    note("Everything on this page as it was at the start, but third person stays on or off.");
    if (changed) settings_save();
}

int over = -1;                  /* the slot whose "Save here" waits for a yes */
void saves() {
    heading("Quicksave");
    const char *no = quick_can_save();
    note("Keeps a scenario as it is now, for later. Only offline, and apart from the game's own saves at its typewriters. "
         "Loading puts you back in the room with your things and your partners; enemies may stand a step from where they were.");
    if (no) ImGui::TextColored(kText, "Saving: %s", no);
    ImGui::Dummy(ImVec2(0, ImGui::GetFontSize() * .3f));
    const int newest = quick_newest();
    for (int i = 0; i < QUICK_SLOTS; i++) {
        const QuickInfo &q = *quick_info(i);
        char name[160];
        ImGui::PushID(i);
        ImGui::BeginDisabled(no != nullptr);
        if (ImGui::Button(over == i ? "Replace it?" : "Save here")) {
            if (q.there && over != i) {
                over = i;
            } else {
                over = -1;
                say(quick_save(i) ? "Saved" : "It couldn't be saved (game-log.txt says why)");
            }
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!q.there || !quick_can_load());
        if (ImGui::Button("Load")) {
            if (quick_load(i)) set_open(false);
            else say("This one can't be loaded (game-log.txt says why)");
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        if (q.there) ImGui::TextUnformatted(quick_name(q, name, sizeof name));
        else ImGui::TextDisabled("empty");
        if (q.there) {
            ImGui::Indent(ImGui::GetFrameHeight());
            ImGui::TextDisabled("%s%s", q.when, i == newest ? "   (the newest)" : "");
            ImGui::Unindent(ImGui::GetFrameHeight());
        }
        ImGui::PopID();
    }
    if (SDL_GetTicks() < said_until) ImGui::TextColored(kGreen, "%s", said);
    heading("Keys");
    bool keys = settings.quick_keys != 0;
    if (ImGui::Checkbox("F5 saves, F8 loads the newest", &keys)) {
        settings.quick_keys = keys;
        settings_save();
    }
    note("F5 takes an empty slot, or else the oldest. Off at the start, so that nobody presses them by mistake.");
    heading("Pause");
    ImGui::BeginDisabled(settings.original != 0);
    bool pages = settings.pages_pause != 0 && !settings.original;
    if (ImGui::Checkbox("The item page and the map stop the game", &pages)) {
        settings.pages_pause = pages;
        settings_save();
    }
    ImGui::EndDisabled();
    note("Only offline. Off at the start: in the original zombies go on while you look for a herb. What you then do with an item takes its "
         "time as always. This window (F1, or both sticks pressed in) and the game's own options (Esc) always stop the game.");
}

void sound() {
    heading("Volume");
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * .7f);
    ImGui::SliderInt("Everything", &settings.volume, 0, 100, "%d %%", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::IsItemDeactivatedAfterEdit()) settings_save();
    bool quiet = settings.quiet_behind != 0;
    if (ImGui::Checkbox("Silent while another window is in front", &quiet)) {
        settings.quiet_behind = quiet;
        settings_save();
    }
    ImGui::Dummy(ImVec2(0, ImGui::GetFontSize() * .4f));
    note("Music and effects have their own volumes in the game's options (Esc). The game is paused while this window is open, so you hear the change once it is closed.");
}

void keyboard() {
    if (ImGui::Button("Back to the first keys")) {
        keys_defaults();
        keys_save();
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Click a key to change it, + to add one, right-click to remove one.");
    const char *last = nullptr;
    ImGui::BeginChild("keys", ImVec2(0, 0));
    static const char *const order[] = {"Walking", "Doing things", "Fighting", "Talking", "Only in menus and on the map", "The PS2's own steering", "The camera"};
    for (const char *want : order) {
        for (int a = 0; a < keys_actions(); a++) {
            const char *what, *group, *name = keys_action(a, &what, &group);
            if (strcmp(group, want) != 0) continue;
            if (last != want) heading(want);
            last = want;
            char label[40];
            snprintf(label, sizeof label, "%s", name);
            label[0] = static_cast<char>(SDL_toupper(label[0]));
            ImGui::PushID(a);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(label);
            int list[6];
            const int n = keys_of(a, list, 6);
            const float from = ImGui::GetContentRegionAvail().x * .24f;
            ImGui::SameLine(from);
            for (int i = 0; i < n; i++) {
                ImGui::PushID(i);
                if (ImGui::Button(keys_key_name(list[i]))) {
                    asking = a;
                    instead = list[i];
                    ask_soon = true;
                }
                if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                    keys_unbind(a, list[i]);
                    keys_save();
                }
                ImGui::PopID();
                ImGui::SameLine();
            }
            if (n < 4 && ImGui::Button("+")) {
                asking = a;
                instead = -1;
                ask_soon = true;
            }
            if (what[0]) {
                ImGui::SameLine();
                const float room = ImGui::GetContentRegionAvail().x;
                ImGui::PushStyleColor(ImGuiCol_Text, kDim);
                if (ImGui::CalcTextSize(what).x > room) {
                    ImGui::NewLine();
                    ImGui::SetCursorPosX(from);
                    ImGui::TextWrapped("%s", what);
                } else {
                    ImGui::TextUnformatted(what);
                }
                ImGui::PopStyleColor();
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

void controller() {
    heading("Connected");
    const char *name = pc_pad_name();
    ImGui::TextUnformatted(name ? name : "No controller. Connect one at any time, it works at once.");
    if (pc_pad_unknown()) {
        note("One that isn't known: its buttons can't be told apart. A file gamecontrollerdb.txt (SDL's list of controllers) beside the game may help:");
        note(pc_pad_unknown());
    }
    note(pc_pad_is_sony() ? "L3 and R3 pressed together open and close this window." : "Both sticks pressed together open and close this window.");
    const float wide = ImGui::GetContentRegionAvail().x * .5f;
    heading("Vibration and sticks");
    ImGui::SetNextItemWidth(wide);
    ImGui::SliderInt("Vibration", &settings.vibration, 0, 100, "%d %%", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        settings_save();
        pc_pad_rumble_test();
    }
    if (name && !pc_pad_can_rumble()) note("This controller has no motors, or doesn't say so.");
    note("The game's own options (Esc) also have a switch for it.");
    ImGui::SetNextItemWidth(wide);
    ImGui::SliderInt("Dead zone", &settings.dead_zone, 0, 60, settings.dead_zone ? "%d %%" : "the PS2 game's", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::IsItemDeactivatedAfterEdit()) settings_save();
    note("How far a stick has to be pushed before it counts. More, if the character walks by itself; less, for a finer feel. "
         "The PS2 game leaves out a third of the way, and slight angles with it; so does \"Original game\".");
    heading("Buttons");
    if (ImGui::Button("Back to the first buttons")) {
        pad_map_defaults();
        settings_save();
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Click one to change it. The one that had it before gets the old one.");
    bool a = settings.confirm_a != 0;
    if (ImGui::Checkbox("Confirm and attack with the lower button (A, or Cross)", &a)) {
        settings.confirm_a = a;
        settings_save();
    }
    note("Off, it is as on a Japanese PS2: the right button (B, Circle) confirms and the lower one cancels and runs.");
    ImGui::Dummy(ImVec2(0, ImGui::GetFontSize() * .3f));
    static const struct { int what; const char *text; } rows[] = {
        {PADDO_CIRCLE, "confirm, attack, use"}, {PADDO_CROSS, "cancel, run (hold); special move while aiming"}, {PADDO_SQUARE, "speak"}, {PADDO_TRIANGLE, "map"},
        {PADDO_R1, "aim at the nearest enemy"}, {PADDO_R2, "aim straight ahead"}, {PADDO_L1, "reload (hold)"}, {PADDO_L2, "with the right stick: names, yes, no"},
        {PADDO_START, "items"}, {PADDO_SELECT, "the game's own options"}, {PADDO_R3, "Wait!"}, {PADDO_L3, "(nothing in play)"},
        {PADDO_UP, "D-pad: walk, turning the character"}, {PADDO_DOWN, "D-pad"}, {PADDO_LEFT, "D-pad"}, {PADDO_RIGHT, "D-pad"},
        {PADDO_TURN, "quick turn, with one button"}, {PADDO_SPECIAL, "special move, with one button (Kevin's kick, a tackle...)"}};
    if (ImGui::BeginTable("pad", 2, ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn("b", ImGuiTableColumnFlags_WidthStretch, .30f);
        ImGui::TableSetupColumn("d", ImGuiTableColumnFlags_WidthStretch, .70f);
        for (const auto &r : rows) {
            /* confirm_a changes the first two round after the map */
            const int what = a && r.what <= PADDO_CROSS ? PADDO_CIRCLE + PADDO_CROSS - r.what : r.what;
            ImGui::PushID(r.what);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::Button(pad_button_name(pad_map[what]))) {
                asking_pad = what;
                ask_soon = true;
            }
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(r.text);
            ImGui::PopID();
        }
        for (const auto &r : {std::pair("Left stick", "walk, by what the camera shows"), std::pair("Right stick", "Go! Come on! Help! Thanks!")}) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(r.first);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(r.second);
        }
        ImGui::EndTable();
    }
    note("With the game's controller type A. Its options (Esc) have five others.");
}

/* Voice chat (voice.cpp). */
void voices() {
    const float em = ImGui::GetFontSize();
    heading("Voice chat");
    bool on = settings.voice != 0, alike = settings.voice_radio != 0;
    if (ImGui::Checkbox("Hear the others and talk to them", &on)) {
        settings.voice = on;
        settings_save();
    }
    char keys[64] = "";
    int list[8], what = 0;
    const char *a, *b;
    while (what < keys_actions() && strcmp(keys_action(what, &a, &b), "talk")) what++;
    for (int i = 0, n = keys_of(what, list, 8); i < n; i++) snprintf(keys + strlen(keys), sizeof keys - strlen(keys), "%s%s", i ? " or " : "", keys_key_name(list[i]));
    char s[300];
    snprintf(s, sizeof s, "Hold %s to talk. What the microphone hears is sent only while you hold it. The key can be changed on the page \"Keyboard and mouse\".", keys[0] ? keys : "the key \"talk\" (it has none now)");
    note(s);
    ImGui::BeginDisabled(!on);
    ImGui::SetNextItemWidth(em * 14);
    if (ImGui::SliderInt("How loud they are", &settings.voice_volume, 0, 200, "%d %%")) settings_save();
    if (ImGui::Checkbox("As over a radio", &alike)) {
        settings.voice_radio = alike;
        settings_save();
    }
    note("On, you hear everybody equally loud wherever they are. Off, it goes by where they stand: quieter far away, muffled behind the next door, nothing from further.");
    static bool trying;
    if (lobby.stage != LOBBY_MATCH) {
        ImGui::Checkbox("Try the microphone", &trying);
        if (trying && on) {
            const float loud = voice_try();
            if (loud < 0) note("No microphone was found.");
            else ImGui::ProgressBar(std::min(1.0f, std::sqrt(loud)), ImVec2(em * 14, 0), "");
        }
    } else {
        trying = false;
        if (on) note(voice_state());
    }
    ImGui::EndDisabled();
}

/* Playing online, on the port's own small server (lobby.cpp, server.cpp). */
void online() {
    const float em = ImGui::GetFontSize();
    const int s = lobby.stage;
    if (s == LOBBY_MATCH || s == LOBBY_LEAVING_TITLE) {
        heading("In a match");
        note("The match goes on behind this window: online nobody can stop the time. Your character stands still while it is open.");
        for (int i = 0; i < lobby.seats; i++) {
            ImGui::BulletText("%s: %s", lobby_people[lobby.seat[i].character & 7], lobby.seat[i].name);
            if (i == lobby.me || !settings.voice) continue;
            bool silent = voice_mute[i] != 0;
            ImGui::PushID(i);
            ImGui::SameLine(ImGui::GetFontSize() * 16);
            if (ImGui::Checkbox("Don't hear him", &silent)) voice_mute[i] = silent;
            ImGui::PopID();
        }
        voices();
        return;
    }
    heading("Online: a first version");
    note("For up to four players, each with his own copy of this port. It uses a small server of its own (outbreak-server, it comes with the port), "
         "not Obsrv. One player starts it, the others type his address (on this computer: 127.0.0.1). Only play with people you trust.");
    if (lobby.said[0]) ImGui::TextColored(ImVec4(1, .75f, .35f, 1), "%s", lobby.said);
    if (s == LOBBY_OFF) {
        ImGui::SetNextItemWidth(em * 14);
        if (ImGui::InputText("Your name", online_settings.name, sizeof online_settings.name)) settings_save();
        ImGui::SetNextItemWidth(em * 14);
        if (ImGui::InputText("Server", online_settings.server, sizeof online_settings.server)) settings_save();
        ImGui::SetNextItemWidth(em * 14);
        if (ImGui::InputText("Password, if it has one", online_settings.password, sizeof online_settings.password, ImGuiInputTextFlags_CharsNoBlank)) settings_save();
        const bool here = lobby_at_title() != 0;
        ImGui::BeginDisabled(!here || !online_settings.name[0]);
        if (ImGui::Button("Connect")) lobby_connect(online_settings.server, online_settings.name, online_settings.password);
        ImGui::EndDisabled();
        if (!here) note("First go to the title, where the menu is.");
        voices();
        return;
    }
    if (s == LOBBY_CONNECTING) {
        ImGui::TextUnformatted("Connecting...");
        if (ImGui::Button("Stop")) lobby_leave();
        return;
    }
    static int scenario, difficulty = 1;
    if (s == LOBBY_LIST) {
        heading("Rooms");
        if (!lobby.rooms) note("There is no room yet. Make one, and the others can join it.");
        for (int i = 0; i < lobby.rooms; i++) {
            const LobbyRoom &r = lobby.room[i];
            ImGui::PushID(r.id);
            ImGui::BeginDisabled(r.players >= LOBBY_SEATS);
            if (ImGui::Button("Join")) lobby_join(r.id);
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%s's room: %s, %s, %d of 4", r.name, lobby_scenarios[std::clamp(r.scenario, 0, 4)], lobby_difficulties[r.difficulty & 3], r.players);
            ImGui::PopID();
        }
        heading("A room of your own");
        ImGui::SetNextItemWidth(em * 14);
        ImGui::Combo("Scenario", &scenario, lobby_scenarios, 5);
        ImGui::SetNextItemWidth(em * 14);
        ImGui::Combo("Difficulty", &difficulty, lobby_difficulties, 4);
        if (ImGui::Button("Make it")) lobby_make(scenario, difficulty);
        ImGui::Dummy(ImVec2(0, em * .5f));
        if (ImGui::Button("Leave the server")) lobby_leave();
        return;
    }
    const bool host = lobby.me == 0;
    heading("The room");
    if (host) {
        int a = lobby.scenario, b = lobby.difficulty;
        ImGui::SetNextItemWidth(em * 14);
        if (ImGui::Combo("Scenario", &a, lobby_scenarios, 5)) lobby_set(a, b);
        ImGui::SetNextItemWidth(em * 14);
        if (ImGui::Combo("Difficulty", &b, lobby_difficulties, 4)) lobby_set(a, b);
    } else {
        ImGui::Text("%s, %s", lobby_scenarios[std::clamp(lobby.scenario, 0, 4)], lobby_difficulties[lobby.difficulty & 3]);
    }
    LobbySeat &mine = lobby.seat[lobby.me & 3];
    int who = mine.character;
    ImGui::SetNextItemWidth(em * 14);
    if (ImGui::Combo("Your character", &who, lobby_people, 8)) lobby_me(who, mine.ready);
    ImGui::Dummy(ImVec2(0, em * .3f));
    bool all = true;
    for (int i = 0; i < lobby.seats; i++) {
        const LobbySeat &p = lobby.seat[i];
        const char *state = i == 0 ? "begins the match" : p.ready ? "ready" : "not ready yet";
        ImGui::TextColored(i == 0 || p.ready ? kGreen : kText, "%s%s: %s, %s", p.name, i == lobby.me ? " (you)" : "", lobby_people[p.character & 7], state);
        if (i && !p.ready) all = false;
    }
    ImGui::Dummy(ImVec2(0, em * .3f));
    if (host) {
        ImGui::BeginDisabled(!all);
        if (ImGui::Button("Begin")) lobby_start();
        ImGui::EndDisabled();
        if (!all) note("Everybody has to be ready first.");
    } else {
        bool ready_now = mine.ready != 0;
        if (ImGui::Checkbox("I am ready", &ready_now)) lobby_me(mine.character, ready_now);
        note("The one who made the room begins the match. This window closes then.");
    }
    if (ImGui::Button("Leave the room")) lobby_leave();
    voices();
}

/* "Press a key": options_event takes the next one. */
void ask() {
    if (ask_soon) {
        ImGui::OpenPopup("Press a key");
        ask_soon = false;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(.5f, .5f));
    if (ImGui::BeginPopupModal("Press a key", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
        if (asking < 0 && asking_pad < 0) {
            ImGui::CloseCurrentPopup();
        } else if (asking_pad >= 0) {
            ImGui::TextUnformatted("Press the button on the controller.");
            ImGui::TextDisabled("Esc: leave it as it is.  Delete: no button for this");
        } else {
            const char *what, *group;
            ImGui::Text("Press the key or mouse button for \"%s\".", keys_action(asking, &what, &group));
            ImGui::TextDisabled("Esc: leave it as it is");
        }
        ImGui::EndPopup();
    }
}

void answer(int key) {
    if (key >= 0) {
        if (instead >= 0) keys_unbind(asking, instead);
        keys_bind(asking, key);
        keys_save();
    }
    asking = instead = -1;
}

void answer_pad(int button) {
    pad_map_bind(asking_pad, button);
    settings_save();
    asking_pad = -1;
}

void set_open(bool on) {
    is_open = on;
    over = -1;
    asking = instead = asking_pad = -1;
    ImGui::GetIO().ClearInputKeys();
}
}  // namespace

extern "C" void options_init(void *win, void *gl, void *ren) {
    window = static_cast<SDL_Window *>(win);
    renderer = static_cast<SDL_Renderer *>(ren);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad | ImGuiConfigFlags_NoMouseCursorChange;
    if (gl) ready = ImGui_ImplSDL2_InitForOpenGL(window, gl) && ImGui_ImplOpenGL3_Init("#version 330");
    else ready = renderer && ImGui_ImplSDL2_InitForSDLRenderer(window, renderer) && ImGui_ImplSDLRenderer2_Init(renderer);
    started = SDL_GetTicks();
}

extern "C" int options_open(void) { return is_open; }
extern "C" void options_close(void) { if (is_open) set_open(false); }
// The title's NETWORK PLAY: the original's leads to the PS2's connection settings, here it's the page "Online".
extern "C" int pc_online_page(void) {
    if (!ready) return 0;
#ifdef VERSION_F2
    display_message("Biohazard Outbreak File 2", "Network play of File 2 isn't made yet in this build.");     // (its overlay netwk)
#else
    set_open(choose_online = true);
#endif
    return 1;
}
extern "C" int options_live(void) { return is_open && (live || SDL_GetTicks() < live_until); }

extern "C" int options_event(const void *ev) {
    const SDL_Event *e = static_cast<const SDL_Event *>(ev);
    if (!ready) return 0;
    if (e->type == SDL_KEYDOWN && e->key.keysym.scancode == SDL_SCANCODE_F1) {
        if (!e->key.repeat) set_open(!is_open);
        return 1;
    }
    if (e->type == SDL_CONTROLLERBUTTONDOWN && asking_pad < 0 &&
        (e->cbutton.button == SDL_CONTROLLER_BUTTON_LEFTSTICK || e->cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK)) {
        SDL_GameController *pad = SDL_GameControllerFromInstanceID(e->cbutton.which);
        if (pad && SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_LEFTSTICK) && SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSTICK)) {
            set_open(!is_open);
            return 1;
        }
    }
    if (!is_open && e->type == SDL_KEYDOWN && settings.quick_keys && !e->key.repeat) {
        if (e->key.keysym.scancode == SDL_SCANCODE_F5) {
            const char *no = quick_can_save();
            say(no ? no : quick_save(quick_oldest()) ? "Saved" : "It couldn't be saved (game-log.txt says why)");
            return 1;
        }
        if (e->key.keysym.scancode == SDL_SCANCODE_F8) {
            const int slot = quick_newest();
            say(slot < 0 ? "There is no quicksave yet" : !quick_can_load() ? "Not now" : quick_load(slot) ? "Loading" : "It can't be loaded (game-log.txt says why)");
            return 1;
        }
    }
    if (!is_open) return 0;
    if (live && e->type == SDL_MOUSEMOTION && (e->motion.state & (SDL_BUTTON_LMASK | SDL_BUTTON_RMASK)) && !ImGui::GetIO().WantCaptureMouse)
        camera3_mouse(e->motion.xrel, e->motion.yrel);
    if (asking_pad >= 0 && !ask_soon) {
        if (e->type == SDL_KEYDOWN && e->key.keysym.scancode == SDL_SCANCODE_ESCAPE) asking_pad = -1;
        else if (e->type == SDL_KEYDOWN && e->key.keysym.scancode == SDL_SCANCODE_DELETE) pad_map[asking_pad] = -1, asking_pad = -1, settings_save();
        else if (e->type == SDL_CONTROLLERBUTTONDOWN) answer_pad(e->cbutton.button);
        else if (e->type == SDL_CONTROLLERAXISMOTION && e->caxis.axis >= SDL_CONTROLLER_AXIS_TRIGGERLEFT && e->caxis.value > 16000)
            answer_pad(e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? PADIN_LT : PADIN_RT);
        if (e->type == SDL_KEYDOWN || e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_CONTROLLERAXISMOTION) return 1;
    }
    if (asking >= 0 && !ask_soon) {
        static const int mouse[] = {-1, KEY_MOUSE_LEFT, KEY_MOUSE_MIDDLE, KEY_MOUSE_RIGHT, KEY_MOUSE_BACK, KEY_MOUSE_FORWARD};
        if (e->type == SDL_KEYDOWN) {
            const SDL_Scancode k = e->key.keysym.scancode;
            if (e->key.repeat || (k >= SDL_SCANCODE_F1 && k <= SDL_SCANCODE_F12) || k >= 256) return 1;
            answer(k == SDL_SCANCODE_ESCAPE ? -1 : static_cast<int>(k));
            return 1;
        }
        if (e->type == SDL_MOUSEBUTTONDOWN) {
            if (e->button.button < SDL_arraysize(mouse)) answer(mouse[e->button.button]);
            return 1;
        }
        if (e->type == SDL_MOUSEWHEEL) {
            if (e->wheel.y) answer(e->wheel.y > 0 ? KEY_WHEEL_UP : KEY_WHEEL_DOWN);
            return 1;
        }
    }
    if (e->type == SDL_KEYDOWN && e->key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
        set_open(false);
        return 1;
    }
    ImGui_ImplSDL2_ProcessEvent(e);
    /* F9-F12 work here too */
    return !(e->type == SDL_KEYDOWN && e->key.keysym.scancode >= SDL_SCANCODE_F9 && e->key.keysym.scancode <= SDL_SCANCODE_F12);
}

extern "C" void options_draw(void) {
    const bool told = SDL_GetTicks() < said_until, hint = told || SDL_GetTicks() - started < 9000;
    static bool on_camera, choose_camera;       // the page "Camera" is the one that is up; it is to be, once
    const bool was_live = live;
    if (!is_open) live_wanted = true, as_aiming = false;
    live = is_open && on_camera && live_wanted && !choose_camera && camera3_can_preview();
    camera3_preview(live, as_aiming);
    if (was_live && !live) choose_camera = is_open;
    const bool cross = (!is_open || live) && camera3_crosshair();
    int talking = 0;
    for (int i = 0; i < 4; i++) talking |= (lobby.stage == LOBBY_MATCH && voice_speaks(i)) << i;
    if (!ready || (!is_open && !hint && !cross && !talking)) return;
    fit(renderer == nullptr);
    if (renderer) ImGui_ImplSDLRenderer2_NewFrame();
    else ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    const ImVec2 all = ImGui::GetIO().DisplaySize, mid(all.x / 2, all.y / 2);
    if (talking) {                              // who speaks, in the corner
        const float em = ImGui::GetFontSize();
        ImDrawList *l = ImGui::GetBackgroundDrawList();
        ImVec2 at(all.x - em * 11, all.y - em * 7);
        for (int i = 0; i < 4; i++) {
            if (!(talking >> i & 1)) continue;
            char s[40];
            snprintf(s, sizeof s, "%s", i == lobby.me ? "You" : lobby.seat[i].name);
            l->AddRectFilled(at, ImVec2(at.x + em * 10, at.y + em * 1.4f), IM_COL32(0, 0, 0, 150), em * .3f);
            l->AddCircleFilled(ImVec2(at.x + em * .8f, at.y + em * .7f), em * .3f, IM_COL32(110, 230, 110, 255));
            l->AddText(ImVec2(at.x + em * 1.6f, at.y + em * .2f), IM_COL32(235, 235, 235, 255), s);
            at.y += em * 1.6f;
        }
    }
    if (cross) draw_crosshair(ImGui::GetBackgroundDrawList(), mid, all.y);
    if (!is_open && hint) {
        ImGui::SetNextWindowPos(ImVec2(all.x / 2, all.y * .03f), ImGuiCond_Always, ImVec2(.5f, 0));
        ImGui::SetNextWindowBgAlpha(.75f);
        ImGui::Begin("hint", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing);
        if (told) {
            ImGui::TextUnformatted(said);
        } else {
            ImGui::TextColored(kGreen, "F1");
            ImGui::SameLine();
            ImGui::TextUnformatted("options: picture, improvements, quicksave, sound, keys, controller, online");
        }
        ImGui::End();
    } else if (is_open) {
        const float high = all.y * (live ? .94f : .84f), wide = live ? all.x * .40f : std::min(all.x * .92f, high * 1.25f), edge = all.y * .03f;
        /* beside the picture: on the side where he doesn't stand */
        if (live) ImGui::SetNextWindowPos(ImVec2(settings.camera_left ? edge : all.x - edge, edge), ImGuiCond_Always, ImVec2(settings.camera_left ? 0.0f : 1.0f, 0));
        else ImGui::SetNextWindowPos(mid, ImGuiCond_Always, ImVec2(.5f, .5f));
        ImGui::SetNextWindowSize(ImVec2(wide, high), ImGuiCond_Always);
        bool keep = true;
        if (ImGui::Begin("OPTIONS", &keep, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse)) {
            static const struct { const char *name; void (*show)(); } tabs[] = {
                {"Picture", picture}, {"Improvements", improved}, {"Camera", camera}, {"Saving and pause", saves}, {"Sound", sound}, {"Keyboard and mouse", keyboard}, {"Controller", controller},
#ifndef VERSION_F2
                {"Online", online},
#endif
                };
            const float foot = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
            if (live) {
                note("Drag beside this window, or use the right stick, to look round.");
                ImGui::BeginChild("page", ImVec2(0, -foot));
                camera();
                ImGui::EndChild();
            } else if (ImGui::BeginTabBar("tabs")) {
                for (const auto &t : tabs) {
                    const bool pick = (choose_camera && t.show == camera) || (choose_online && t.show == online);
                    if (!ImGui::BeginTabItem(t.name, nullptr, pick ? ImGuiTabItemFlags_SetSelected : 0)) continue;
                    if (!choose_camera) {
                        if (on_camera && t.show != camera) live_wanted = true;          // (coming back to it shows the picture again)
                        on_camera = t.show == camera;
                        if (on_camera == false && t.show == online) choose_online = false;
                    } else if (pick) {
                        choose_camera = false;
                    }
                    ImGui::BeginChild("page", ImVec2(0, -foot));
                    t.show();
                    ImGui::EndChild();
                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }
            ImGui::Separator();
            if (ImGui::Button("Back to the game")) keep = false;
            ImGui::SameLine();
            if (live) {
                if (ImGui::Button("All pages")) live_wanted = false;
            } else {
                ImGui::TextDisabled(lobby_in_match() ? "F1 or Esc closes this window. The match goes on meanwhile." : "F1 or Esc closes this window. The game waits meanwhile.");
            }
            ask();
        }
        ImGui::End();
        if (!keep) set_open(false);
    }
    ImGui::Render();
    if (renderer) ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
    else ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
#else
extern "C" int pc_online_page(void) { return 0; }       // (no window)
#endif
