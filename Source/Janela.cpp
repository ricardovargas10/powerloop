// O que é direto do Windows nas janelas do app e do launcher: barra de cima escura, abrir o app no mesmo ícone
// da barra de tarefas e trazer ele para a frente.
#include <windows.h>
#include <dwmapi.h>
#include <string>
#pragma comment (lib, "dwmapi.lib")

void barraEscura (void* nativeHandle)
{
    auto hwnd = static_cast<HWND> (nativeHandle);
    if (hwnd == nullptr)
        return;

    BOOL escuro = TRUE;
    DwmSetWindowAttribute (hwnd, 20 /* modo escuro */, &escuro, sizeof (escuro));

    COLORREF fundo = RGB (13, 13, 12), texto = RGB (245, 243, 236), borda = RGB (43, 43, 40);      // menu, texto e painel-2 (ui/aparencia/cores.css)
    DwmSetWindowAttribute (hwnd, 35 /* cor da barra */,  &fundo, sizeof (fundo));
    DwmSetWindowAttribute (hwnd, 36 /* cor do texto */,  &texto, sizeof (texto));
    DwmSetWindowAttribute (hwnd, 34 /* cor da borda */,  &borda, sizeof (borda));
}

namespace
{
    struct BuscaJanela { std::wstring pasta; HWND achada = nullptr; };

    // janela principal, já visível, de um PowerLoop.exe que está dentro da pasta de versões
    BOOL CALLBACK conferirJanela (HWND hwnd, LPARAM dados)
    {
        auto& busca = *reinterpret_cast<BuscaJanela*> (dados);
        if (! IsWindowVisible (hwnd) || GetWindow (hwnd, GW_OWNER) != nullptr || GetWindowTextLengthW (hwnd) == 0)
            return TRUE;

        DWORD pid = 0;
        GetWindowThreadProcessId (hwnd, &pid);
        auto processo = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (processo == nullptr)
            return TRUE;

        wchar_t caminho[1024] = {};
        DWORD tamanho = 1024;
        const bool leu = QueryFullProcessImageNameW (processo, 0, caminho, &tamanho) != 0;
        CloseHandle (processo);

        const std::wstring exe (caminho), nome (L"\\PowerLoop.exe");
        if (leu && exe.size() > busca.pasta.size() + nome.size()
            && _wcsnicmp (exe.c_str(), busca.pasta.c_str(), busca.pasta.size()) == 0
            && _wcsicmp (exe.c_str() + exe.size() - nome.size(), nome.c_str()) == 0)
        {
            busca.achada = hwnd;
            return FALSE;
        }
        return TRUE;
    }
}

// Abre o PowerLoop com a identificação do launcher na barra de tarefas. Sem isso o Windows trata os dois .exe como
// programas diferentes e mostra um segundo ícone ao lado do que a pessoa fixou.
// A identificação de um programa sem uma própria é o caminho do .exe: a mesma que o atalho fixado do launcher usa.
bool abrirNoIconeDoLauncher (const wchar_t* exe, const wchar_t* argumentos, const wchar_t* launcher)
{
    std::wstring linha = L"\"" + std::wstring (exe) + L"\" " + argumentos, id (launcher);

    STARTUPINFOW inicio {};
    inicio.cb = sizeof (inicio);
    inicio.dwFlags = STARTF_TITLEISAPPID;
    inicio.lpTitle = id.data();

    PROCESS_INFORMATION processo {};
    if (! CreateProcessW (exe, linha.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &inicio, &processo))
        return false;

    CloseHandle (processo.hThread);
    CloseHandle (processo.hProcess);
    return true;
}

// Põe a janela do PowerLoop por cima das outras. Devolve false enquanto ela ainda não apareceu.
// Quem chama é o launcher: o Windows só deixa trocar a janela da frente a partir de quem está nela.
bool trazerPowerLoopPraFrente (const wchar_t* pastaVersoes)
{
    BuscaJanela busca { pastaVersoes };
    EnumWindows (conferirJanela, reinterpret_cast<LPARAM> (&busca));
    if (busca.achada == nullptr)
        return false;

    if (GetForegroundWindow() == busca.achada)
        return true;
    if (IsIconic (busca.achada))
        ShowWindowAsync (busca.achada, SW_RESTORE);

    // sobe na pilha de janelas (sem deixar fixa no topo) e recebe o foco
    if ((GetWindowLongPtrW (busca.achada, GWL_EXSTYLE) & WS_EX_TOPMOST) == 0)
    {
        constexpr UINT soOrdem = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS;
        SetWindowPos (busca.achada, HWND_TOPMOST, 0, 0, 0, 0, soOrdem);
        SetWindowPos (busca.achada, HWND_NOTOPMOST, 0, 0, 0, 0, soOrdem);
    }
    SetForegroundWindow (busca.achada);
    return true;
}
