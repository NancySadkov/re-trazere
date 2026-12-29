/* Windows through SDL3: window, sound, keyboard, mouse, time */
#include <SDL3/SDL.h>
#include "machine.h"
#include "host.h"

namespace pc {

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *picture, *enlarged;
static SDL_AudioStream *audio;
static bool full_screen;
constexpr int WIDTH = 320, HEIGHT = 200, SCALE_X = 4, SCALE_Y = 5;         /* the pixels of the monitor were higher than wide: 320 x 200 on 4:3 */

uint64_t host_time() { return SDL_GetTicksNS(); }

void host_sleep_until(uint64_t time)
{
    uint64_t now = SDL_GetTicksNS();

    if (time > now) SDL_DelayPrecise(time - now < 100000000 ? time - now : 100000000);
}

void host_error(const char *text)
{
    if (window) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The Four Crystals of Trazere", text, window);
}

bool host_open(int scale, bool full)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) return false;
    full_screen = full;
    window = SDL_CreateWindow("The Four Crystals of Trazere", WIDTH * scale, WIDTH * 3 / 4 * scale, SDL_WINDOW_RESIZABLE | (full ? SDL_WINDOW_FULLSCREEN : 0));
    if (!window || !(renderer = SDL_CreateRenderer(window, nullptr))) return false;
    picture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    enlarged = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, WIDTH * SCALE_X, HEIGHT * SCALE_Y);
    if (!picture || !enlarged) return false;
    SDL_SetTextureScaleMode(picture, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureScaleMode(enlarged, SDL_SCALEMODE_LINEAR);
    SDL_HideCursor();                                       /* the game draws its own pointer */

    SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, 48000};
    audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (audio) SDL_ResumeAudioStreamDevice(audio);          /* without a sound card the game is silent */
    return true;
}

void host_audio(const int16_t *samples, int count)
{
    static const int16_t silence[48000 / 20 * 2] = {0};
    int queued;

    if (!audio) return;
    queued = SDL_GetAudioStreamQueued(audio);
    if (queued == 0) SDL_PutAudioStreamData(audio, silence, sizeof(silence));      /* 50 ms in stock */
    else if (queued > 48000 / 5 * 4) return;                /* too late already: leave some out */
    SDL_PutAudioStreamData(audio, samples, count * 4);
}

/* ------------------------------------------------------------------ keyboard: scan codes of the PC, 100h = with prefix E0h */
static int scan_code(SDL_Scancode key)
{
    static const uint8_t letters[26] = {0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
        0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c};
    static const uint8_t keypad[10] = {0x4f, 0x50, 0x51, 0x4b, 0x4c, 0x4d, 0x47, 0x48, 0x49, 0x52};       /* 1 to 9, 0 */

    if (key >= SDL_SCANCODE_A && key <= SDL_SCANCODE_Z) return letters[key - SDL_SCANCODE_A];
    if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_0) return key - SDL_SCANCODE_1 + 2;
    if (key >= SDL_SCANCODE_F1 && key <= SDL_SCANCODE_F10) return key - SDL_SCANCODE_F1 + 0x3b;
    if (key >= SDL_SCANCODE_KP_1 && key <= SDL_SCANCODE_KP_0) return keypad[key - SDL_SCANCODE_KP_1];
    switch (key) {
    case SDL_SCANCODE_RETURN: return 0x1c;
    case SDL_SCANCODE_ESCAPE: return 1;
    case SDL_SCANCODE_BACKSPACE: return 0xe;
    case SDL_SCANCODE_TAB: return 0xf;
    case SDL_SCANCODE_SPACE: return 0x39;
    case SDL_SCANCODE_MINUS: return 0xc;
    case SDL_SCANCODE_EQUALS: return 0xd;
    case SDL_SCANCODE_LEFTBRACKET: return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;
    case SDL_SCANCODE_BACKSLASH: return 0x2b;
    case SDL_SCANCODE_SEMICOLON: return 0x27;
    case SDL_SCANCODE_APOSTROPHE: return 0x28;
    case SDL_SCANCODE_GRAVE: return 0x29;
    case SDL_SCANCODE_COMMA: return 0x33;
    case SDL_SCANCODE_PERIOD: return 0x34;
    case SDL_SCANCODE_SLASH: return 0x35;
    case SDL_SCANCODE_CAPSLOCK: return 0x3a;
    case SDL_SCANCODE_F11: return 0x57;
    case SDL_SCANCODE_F12: return 0x58;
    case SDL_SCANCODE_LCTRL: return 0x1d;
    case SDL_SCANCODE_LSHIFT: return 0x2a;
    case SDL_SCANCODE_RSHIFT: return 0x36;
    case SDL_SCANCODE_LALT: return 0x38;
    case SDL_SCANCODE_RCTRL: return 0x11d;
    case SDL_SCANCODE_RALT: return 0x138;
    case SDL_SCANCODE_NUMLOCKCLEAR: return 0x45;
    case SDL_SCANCODE_PAUSE: return 0x45;
    case SDL_SCANCODE_SCROLLLOCK: return 0x46;
    case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
    case SDL_SCANCODE_KP_MINUS: return 0x4a;
    case SDL_SCANCODE_KP_PLUS: return 0x4e;
    case SDL_SCANCODE_KP_PERIOD: return 0x53;
    case SDL_SCANCODE_KP_ENTER: return 0x11c;
    case SDL_SCANCODE_KP_DIVIDE: return 0x135;
    case SDL_SCANCODE_HOME: return 0x147;
    case SDL_SCANCODE_UP: return 0x148;
    case SDL_SCANCODE_PAGEUP: return 0x149;
    case SDL_SCANCODE_LEFT: return 0x14b;
    case SDL_SCANCODE_RIGHT: return 0x14d;
    case SDL_SCANCODE_END: return 0x14f;
    case SDL_SCANCODE_DOWN: return 0x150;
    case SDL_SCANCODE_PAGEDOWN: return 0x151;
    case SDL_SCANCODE_INSERT: return 0x152;
    case SDL_SCANCODE_DELETE: return 0x153;
    default: return 0;
    }
}

static int keys[64], key_first, key_count;                  /* + 80h: released */

static void next_key()
{
    int key;

    if (key_count == 0) return;
    key = keys[key_first++ & 63];
    key_count--;
    if (key & 0x100) key_code(0xe0);
    key_code((uint8_t)key);
}

/* ------------------------------------------------------------------ window */
static SDL_FRect screen_place()
{
    int w, h;
    SDL_FRect r;

    SDL_GetRenderOutputSize(renderer, &w, &h);
    if (w * 3 > h * 4) { r.h = (float)h; r.w = h * 4 / 3.f; } else { r.w = (float)w; r.h = w * 3 / 4.f; }
    r.x = (w - r.w) / 2;
    r.y = (h - r.h) / 2;
    return r;
}

static void draw_window()
{
    static uint32_t pixels[WIDTH * HEIGHT];
    SDL_FRect place = screen_place();

    render(pixels);
    SDL_UpdateTexture(picture, nullptr, pixels, WIDTH * 4);
    SDL_SetRenderTarget(renderer, enlarged);
    SDL_RenderTexture(renderer, picture, nullptr, nullptr);
    SDL_SetRenderTarget(renderer, nullptr);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, enlarged, nullptr, &place);
    SDL_RenderPresent(renderer);
}

static void mouse_moved(float window_x, float window_y)
{
    SDL_FRect place = screen_place();
    float x, y;

    SDL_RenderCoordinatesFromWindow(renderer, window_x, window_y, &x, &y);
    x = (x - place.x) * WIDTH / place.w;
    y = (y - place.y) * HEIGHT / place.h;
    mouse_x = x < 0 ? 0 : x > WIDTH - 1 ? WIDTH - 1 : (int)x;
    mouse_y = y < 0 ? 0 : y > HEIGHT - 1 ? HEIGHT - 1 : (int)y;
}

#ifdef HARNESS
/* A run without a user: the file TRAZERE_SCRIPT has lines "MILLISECONDS COMMAND", the time counted from the line before:
   key HEX (scan code, pressed and released) | move X Y | down BUTTONS | up | shot FILE.bmp | quit */
static void play_script()
{
    static FILE *script;
    static uint64_t next;
    static char command[256];
    static int release;
    const char *name = SDL_getenv("TRAZERE_SCRIPT");
    unsigned x, y, wait;

    if (!script && (!name || !(script = fopen(name, "r")))) return;
    if (release && key_count == 0) { keys[(key_first + key_count++) & 63] = release; release = 0; }
    while (true) {
        if (command[0] == 0) {
            if (fscanf(script, "%u %255[^\n]", &wait, command) != 2) return;
            next = (next ? next : SDL_GetTicks()) + wait;
        }
        if (SDL_GetTicks() < next) return;
        if (sscanf(command, "key %x", &x) == 1) { keys[(key_first + key_count++) & 63] = x; release = x | 0x80; }
        else if (sscanf(command, "move %u %u", &x, &y) == 2) { mouse_x = x; mouse_y = y; }
        else if (sscanf(command, "down %u", &x) == 1) mouse_buttons = x;
        else if (!strncmp(command, "up", 2)) mouse_buttons = 0;
        else if (!strncmp(command, "shot ", 5)) {
            static uint32_t pixels[WIDTH * HEIGHT];
            render(pixels);
            SDL_Surface *s = SDL_CreateSurfaceFrom(WIDTH, HEIGHT, SDL_PIXELFORMAT_XRGB8888, pixels, WIDTH * 4);
            SDL_SaveBMP(s, command + 5);
            SDL_DestroySurface(s);
        } else if (!strncmp(command, "quit", 4)) { close_files(); SDL_Quit(); exit(0); }
        command[0] = 0;
    }
}
#endif

void host_poll()
{
    SDL_Event e;
    int code, bit;

    while (SDL_PollEvent(&e))
        switch (e.type) {
        case SDL_EVENT_QUIT:
            close_files();
            SDL_Quit();
            exit(0);
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            if (e.key.scancode == SDL_SCANCODE_RETURN && (e.key.mod & SDL_KMOD_ALT)) {
                if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) SDL_SetWindowFullscreen(window, full_screen = !full_screen);
                break;
            }
            code = scan_code(e.key.scancode);
            if (code != 0 && key_count < 64) keys[(key_first + key_count++) & 63] = code | (e.type == SDL_EVENT_KEY_UP ? 0x80 : 0);
            break;
        case SDL_EVENT_MOUSE_MOTION: mouse_moved(e.motion.x, e.motion.y); break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            bit = e.button.button == SDL_BUTTON_LEFT ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 0;
            mouse_moved(e.button.x, e.button.y);
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) mouse_buttons |= bit;
            else mouse_buttons &= ~bit;
            break;
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_RESIZED: screen_changed = true; break;
        }
#ifdef HARNESS
    play_script();
#endif
    next_key();
    if (screen_changed || video_mode == 0x13 || video_mode == 4 || video_mode == 9) draw_window();      /* these modes are written like memory */
    screen_changed = false;
}

}
