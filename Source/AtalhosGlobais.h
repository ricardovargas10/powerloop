#pragma once
#include <JuceHeader.h>
#include <thread>
#include <mutex>
#include <atomic>
#include <memory>
#include <vector>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

// Atalhos globais: funcionam com o PowerLoop em segundo plano (atrás do OBS, de um jogo) e pelo Stream Deck
// (ação "Atalho"/Hotkey). Uma thread própria registra as teclas no Windows (RegisterHotKey) e espera as mensagens.
// Os atalhos chegam no formato da tela: "Ctrl+Alt+Shift+KeyZ" (o código físico da tecla, como no KeyboardEvent.code).
class AtalhosGlobais
{
public:
    std::function<void (const juce::String&)> aoDisparar;   // ação disparada (thread da tela)
    std::function<void (const juce::StringArray&)> aoFalhar; // ações que o Windows recusou: atalho já em uso por outro programa

    AtalhosGlobais() = default;
    ~AtalhosGlobais() { parar(); }

    // lista: [{ acao, combo }]. Troca todos os atalhos de uma vez.
    void definir (const juce::var& lista)
    {
        std::vector<Item> novos;
        if (auto* arr = lista.getArray())
            for (auto& v : *arr)
            {
                Item it;
                it.acao = v["acao"].toString();
                if (it.acao.isNotEmpty() && converte (v["combo"].toString(), it.mods, it.vk))
                    novos.push_back (it);
            }
       #if JUCE_WINDOWS
        {
            const std::lock_guard<std::mutex> g (trava);
            pendentes = std::move (novos);
        }
        if (! linha.joinable())
        {
            linha = std::thread ([this] { rodar(); });
            pronta.wait (2000);
        }
        else if (idLinha.load() != 0)
            PostThreadMessage (idLinha.load(), WM_APP + 1, 0, 0);
       #endif
    }

private:
    struct Item { juce::String acao; unsigned int mods = 0, vk = 0; };

    std::vector<Item> pendentes, registrados;
    std::mutex trava;
    std::thread linha;
    std::atomic<unsigned long> idLinha { 0 };
    juce::WaitableEvent pronta;
    std::shared_ptr<int> vivo = std::make_shared<int> (1);   // os avisos para a tela só chegam enquanto este objeto existir

    void parar()
    {
       #if JUCE_WINDOWS
        if (linha.joinable())
        {
            if (idLinha.load() != 0) PostThreadMessage (idLinha.load(), WM_APP + 2, 0, 0);
            linha.join();
        }
       #endif
        vivo.reset();
    }

   #if JUCE_WINDOWS
    void rodar()
    {
        MSG msg;
        PeekMessage (&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);   // cria a fila de mensagens desta thread
        idLinha.store (GetCurrentThreadId());
        pronta.signal();
        aplicar();

        while (GetMessage (&msg, nullptr, 0, 0) > 0)
        {
            if (msg.message == WM_HOTKEY)
            {
                const int i = (int) msg.wParam - 1;
                if (i >= 0 && i < (int) registrados.size())
                {
                    const auto acao = registrados[(size_t) i].acao;
                    std::weak_ptr<int> v = vivo;
                    juce::MessageManager::callAsync ([this, v, acao] { if (! v.expired() && aoDisparar) aoDisparar (acao); });
                }
            }
            else if (msg.message == WM_APP + 1) aplicar();
            else if (msg.message == WM_APP + 2) break;
        }

        for (int i = 0; i < (int) registrados.size(); ++i) UnregisterHotKey (nullptr, i + 1);
    }

    void aplicar()
    {
        for (int i = 0; i < (int) registrados.size(); ++i) UnregisterHotKey (nullptr, i + 1);
        {
            const std::lock_guard<std::mutex> g (trava);
            registrados = pendentes;
        }
        juce::StringArray falhas;
        for (int i = 0; i < (int) registrados.size(); ++i)
            if (! RegisterHotKey (nullptr, i + 1, registrados[(size_t) i].mods | MOD_NOREPEAT, registrados[(size_t) i].vk))
                falhas.add (registrados[(size_t) i].acao);

        std::weak_ptr<int> v = vivo;
        juce::MessageManager::callAsync ([this, v, falhas] { if (! v.expired() && aoFalhar) aoFalhar (falhas); });
    }
   #endif

public:
    // "Ctrl+Alt+Shift+KeyZ" → modificadores + tecla virtual do Windows
    static bool converte (const juce::String& combo, unsigned int& mods, unsigned int& vk)
    {
       #if JUCE_WINDOWS
        auto partes = juce::StringArray::fromTokens (combo, "+", "");
        if (partes.isEmpty()) return false;
        const auto code = partes[partes.size() - 1];
        mods = 0;
        for (int i = 0; i < partes.size() - 1; ++i)
        {
            if (partes[i] == "Ctrl")       mods |= MOD_CONTROL;
            else if (partes[i] == "Alt")   mods |= MOD_ALT;
            else if (partes[i] == "Shift") mods |= MOD_SHIFT;
        }
        vk = 0;
        if (code.startsWith ("Key") && code.length() == 4)            vk = (unsigned int) code[3];
        else if (code.startsWith ("Digit") && code.length() == 6)     vk = (unsigned int) code[5];
        else if (code.startsWith ("Numpad") && code.length() == 7 && juce::CharacterFunctions::isDigit (code[6]))
            vk = (unsigned int) (VK_NUMPAD0 + (code[6] - '0'));
        else if (code.startsWith ("F") && code.substring (1).containsOnly ("0123456789"))
        {
            const int n = code.substring (1).getIntValue();
            if (n >= 1 && n <= 24) vk = (unsigned int) (VK_F1 + n - 1);
        }
        else
        {
            struct Par { const char* nome; unsigned int vk; };
            static const Par fixos[] = { { "Space", VK_SPACE }, { "Enter", VK_RETURN }, { "Tab", VK_TAB },
                { "ArrowUp", VK_UP }, { "ArrowDown", VK_DOWN }, { "ArrowLeft", VK_LEFT }, { "ArrowRight", VK_RIGHT },
                { "Home", VK_HOME }, { "End", VK_END }, { "PageUp", VK_PRIOR }, { "PageDown", VK_NEXT },
                { "Insert", VK_INSERT }, { "Delete", VK_DELETE }, { "Pause", VK_PAUSE }, { "ScrollLock", VK_SCROLL },
                { "NumpadAdd", VK_ADD }, { "NumpadSubtract", VK_SUBTRACT }, { "NumpadMultiply", VK_MULTIPLY },
                { "NumpadDivide", VK_DIVIDE }, { "NumpadDecimal", VK_DECIMAL } };
            for (auto& p : fixos) if (code == p.nome) vk = p.vk;

            // teclas de pontuação: pela posição física, convertida para o teclado instalado (ABNT2, US…)
            struct Scan { const char* nome; unsigned int sc; };
            static const Scan pos[] = { { "Minus", 0x0C }, { "Equal", 0x0D }, { "BracketLeft", 0x1A }, { "BracketRight", 0x1B },
                { "Semicolon", 0x27 }, { "Quote", 0x28 }, { "Backquote", 0x29 }, { "Backslash", 0x2B }, { "Comma", 0x33 },
                { "Period", 0x34 }, { "Slash", 0x35 }, { "IntlBackslash", 0x56 }, { "IntlRo", 0x73 } };
            for (auto& s : pos) if (code == s.nome) vk = MapVirtualKeyW (s.sc, MAPVK_VSC_TO_VK);
        }
        return vk != 0;
       #else
        juce::ignoreUnused (combo, mods, vk);
        return false;
       #endif
    }

    JUCE_DECLARE_NON_COPYABLE (AtalhosGlobais)
};
