// Barra de cima da janela escura (no lugar da faixa branca do Windows).
#include <windows.h>
#include <dwmapi.h>
#pragma comment (lib, "dwmapi.lib")

void barraEscura (void* nativeHandle)
{
    auto hwnd = static_cast<HWND> (nativeHandle);
    if (hwnd == nullptr)
        return;

    BOOL escuro = TRUE;
    DwmSetWindowAttribute (hwnd, 20 /* modo escuro */, &escuro, sizeof (escuro));

    COLORREF fundo = RGB (13, 14, 16), texto = RGB (231, 233, 238), borda = RGB (44, 48, 55);
    DwmSetWindowAttribute (hwnd, 35 /* cor da barra */,  &fundo, sizeof (fundo));
    DwmSetWindowAttribute (hwnd, 36 /* cor do texto */,  &texto, sizeof (texto));
    DwmSetWindowAttribute (hwnd, 34 /* cor da borda */,  &borda, sizeof (borda));
}
