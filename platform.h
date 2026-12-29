#if defined(__wasm__)
#include "browser.h"
#else
#ifdef TEST
#include "test.h"
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <wchar.h>
#include <windows.h>
#include <windowsx.h>
static LRESULT CALLBACK message(HWND win, UINT msg, WPARAM w, LPARAM l) {
  RECT r;
  GetClientRect(win, &r);
  if (msg == WM_CLOSE || msg == WM_DESTROY) {
    closed = 1;
    return 0;
  }
  if (msg == WM_CHAR) {
    keypress((int)w);
    return 0;
  }
  if (msg == WM_KEYDOWN) {
    if (w == VK_DOWN)
      scroll += 60;
    if (w == VK_UP)
      scroll -= 60;
    if (w == VK_NEXT)
      scroll += 500;
    if (w == VK_PRIOR)
      scroll -= 500;
    return 0;
  }
  if (msg == WM_MOUSEWHEEL) {
    wheel += GET_WHEEL_DELTA_WPARAM(w) / 120;
    return 0;
  }
  if (msg == WM_MOUSEMOVE || msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP) {
    pointer(GET_X_LPARAM(l) * W / max2(1, r.right),
            GET_Y_LPARAM(l) * H / max2(1, r.bottom));
    if (msg == WM_LBUTTONDOWN) {
      SetCapture(win);
      down();
    }
    if (msg == WM_LBUTTONUP) {
      held = drag = 0;
      ReleaseCapture();
    }
    return 0;
  }
  if (msg == WM_ERASEBKGND)
    return 1;
  return DefWindowProcA(win, msg, w, l);
}
int WINAPI WinMain(HINSTANCE h, HINSTANCE old, LPSTR args, int show) {
  (void)old;
  (void)args;
  /* Older MinGW import libraries lack SetProcessDPIAware. */
  typedef BOOL (WINAPI *EnableDpiFn)(void);
  HMODULE user32 = GetModuleHandleW(L"user32.dll");
  if (user32) {
    EnableDpiFn enableDpi =
        (EnableDpiFn)GetProcAddress(user32, "SetProcessDPIAware");
    if (enableDpi)
      enableDpi();
  }
  wchar_t path[32768];
  DWORD length = GetModuleFileNameW(NULL, path, 32768);
  if (!length || length >= 32768)
    return 1;
  wchar_t *p = wcsrchr(path, L'\\');
  if (p) {
    *p = 0;
    SetCurrentDirectoryW(path);
  }
  if (GetFileAttributesA("public/Regular.ttf") == INVALID_FILE_ATTRIBUTES ||
      GetFileAttributesA("public/Bold.ttf") ==
      INVALID_FILE_ATTRIBUTES) {
    MessageBoxA(
        NULL, "Extract the entire ZIP first. Keep public next to AeroFlow.exe.",
        "AeroFlow", MB_OK);
    return 1;
  }
  initfonts();
  buildlab();
  reset();
  WNDCLASSA wc = {0};
  wc.lpfnWndProc = message;
  wc.hInstance = h;
  wc.lpszClassName = "AeroFlow";
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  RegisterClassA(&wc);
  HWND win = CreateWindowA("AeroFlow", "AeroFlow  |  Airport & DSA",
                           WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, W,
                           H, NULL, NULL, h, NULL);
  if (!win)
    return 1;
  ShowWindow(win, SW_MAXIMIZE);
  BITMAPINFO bmi = {0};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = W;
  bmi.bmiHeader.biHeight = -H;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  DWORD last = GetTickCount();
  while (!closed) {
    MSG m;
    while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
      TranslateMessage(&m);
      DispatchMessageA(&m);
    }
    DWORD now = GetTickCount();
    screen(fmin(.15, (now - last) / 1000.));
    last = now;
    RECT r;
    GetClientRect(win, &r);
    HDC dc = GetDC(win);
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, NULL);
    StretchDIBits(dc, 0, 0, r.right, r.bottom, 0, 0, W, H, px, &bmi,
                  DIB_RGB_COLORS, SRCCOPY);
    ReleaseDC(win, dc);
    Sleep(16);
  }
  return 0;
}
#else
#include <SDL2/SDL.h>
int main(void) {
  if (SDL_Init(SDL_INIT_VIDEO))
    return 1;
  SDL_Window *win =
      SDL_CreateWindow("AeroFlow  |  Airport & DSA", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, 1188, 765, SDL_WINDOW_RESIZABLE);
  SDL_Renderer *renderer = SDL_CreateRenderer(win, -1, 0);
  if (!win || !renderer) {
    fprintf(stderr, "%s\n", SDL_GetError());
    return 1;
  }
  SDL_RenderSetLogicalSize(renderer, W, H);
  SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                           SDL_TEXTUREACCESS_STREAMING, W, H);
  initfonts();
  reset();
  buildlab();
  SDL_StartTextInput();
  Uint32 last = SDL_GetTicks();
  while (!closed) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      switch (e.type) {
      case SDL_QUIT:
        closed = 1;
        break;
      case SDL_MOUSEMOTION:
        pointer(e.motion.x, e.motion.y);
        break;
      case SDL_MOUSEBUTTONDOWN:
        pointer(e.button.x, e.button.y);
        down();
        break;
      case SDL_MOUSEBUTTONUP:
        held = drag = 0;
        break;
      case SDL_MOUSEWHEEL:
        wheel += e.wheel.y;
        break;
      case SDL_TEXTINPUT:
        for (char *p = e.text.text; *p; p++)
          keypress(*p);
        break;
      case SDL_KEYDOWN: {
        int k = e.key.keysym.sym;
        if (k < 32)
          keypress(k);
        if (k == SDLK_a && (e.key.keysym.mod & KMOD_CTRL))
          keypress(1);
        if (k == SDLK_UP)
          scroll -= 60;
        if (k == SDLK_DOWN)
          scroll += 60;
        if (k == SDLK_PAGEUP)
          scroll -= 500;
        if (k == SDLK_PAGEDOWN)
          scroll += 500;
        break;
      }
      }
    }
    Uint32 now = SDL_GetTicks();
    screen(fmin(.15, (now - last) * .001));
    last = now;
    SDL_UpdateTexture(texture, NULL, px, W * 4);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
    SDL_Delay(16);
    if (getenv("AEROFLOW_SMOKE"))
      closed = 1;
  }
  SDL_DestroyTexture(texture);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(win);
  SDL_Quit();
  return 0;
}
#endif
#endif
