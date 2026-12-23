#pragma once

#include <JuceHeader.h>

#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>

// Registro de erros: um arquivo de texto no computador da pessoa (%APPDATA%/PowerLoop/registro.txt), com a hora de cada evento.
// Nada é enviado para lugar nenhum. Passou de 512 KB, o arquivo vira registro-anterior.txt e começa outro.
struct Registro
{
    static void abrir (const juce::File& pasta)
    {
        const juce::ScopedLock sl (trava());
        pasta.createDirectory();
        arquivo() = pasta.getChildFile ("registro.txt");
        if (arquivo().getSize() > 512 * 1024) arquivo().moveFileTo (pasta.getChildFile ("registro-anterior.txt"));
    }

    static void escrever (const juce::String& texto)
    {
        const juce::ScopedLock sl (trava());
        if (arquivo() == juce::File()) return;
        arquivo().appendText (juce::Time::getCurrentTime().formatted ("%d/%m/%Y %H:%M:%S  ") + texto.trimEnd().replace ("\n", "\n    ") + "\n", false, false, "\r\n");
    }

    // O app caiu: anota o erro do Windows e o caminho até ele, em endereços do programa (PowerLoop+0x...).
    // Para traduzir: o .pdb da mesma versão, que o empacotar.ps1 guarda em dist/simbolos.
    static void caiu (void* erroDoWindows)
    {
        juce::String txt ("Fechou com erro");
        const auto base = (juce::pointer_sized_uint) GetModuleHandleW (nullptr);
        auto lugar = [base] (void* p) { return "PowerLoop+0x" + juce::String::toHexString ((juce::int64) ((juce::pointer_sized_uint) p - base)); };
        if (auto* e = static_cast<EXCEPTION_POINTERS*> (erroDoWindows))
            txt << " " << juce::String::toHexString ((juce::int64) (juce::uint32) e->ExceptionRecord->ExceptionCode) << " em " << lugar (e->ExceptionRecord->ExceptionAddress);
        void* pilha[40] {};
        const int n = CaptureStackBackTrace (0, 40, pilha, nullptr);
        for (int i = 0; i < n; ++i)
        {
            HMODULE dono = nullptr;
            GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR) pilha[i], &dono);
            if ((juce::pointer_sized_uint) dono == base) txt << "\n" << lugar (pilha[i]);
        }
        escrever (txt);
    }

private:
    static juce::CriticalSection& trava() { static juce::CriticalSection t; return t; }
    static juce::File& arquivo() { static juce::File f; return f; }
};
