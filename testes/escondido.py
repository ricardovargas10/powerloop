"""Roda um comando em uma área de trabalho separada do Windows: as janelas que ele abre (o PowerLoop de teste, Salvar como, navegador)
não aparecem na tela e não pegam o teclado de quem está usando o computador.

    python testes/escondido.py <comando> [opções]
    esconder()      no começo de um programa em Python: ele se abre de novo na área separada

Se a área não puder ser criada, o comando não roda. Se este programa for interrompido, o Windows fecha tudo o que ele abriu.
"""
import ctypes as c
import msvcrt
import os
import subprocess
import sys
from ctypes import wintypes as w

AREA, MARCA = "PowerLoopTestes", "POWERLOOP_ESCONDIDO"


class Inicio(c.Structure):
    _fields_ = [("cb", w.DWORD), ("r1", w.LPWSTR), ("lpDesktop", w.LPWSTR), ("lpTitle", w.LPWSTR), ("medidas", w.DWORD * 7), ("dwFlags", w.DWORD),
                ("wShow", w.WORD), ("cbR2", w.WORD), ("r2", c.c_void_p), ("hIn", w.HANDLE), ("hOut", w.HANDLE), ("hErr", w.HANDLE)]


class Processo(c.Structure):
    _fields_ = [("hProcess", w.HANDLE), ("hThread", w.HANDLE), ("pid", w.DWORD), ("tid", w.DWORD)]


class Limites(c.Structure):  # JOBOBJECT_EXTENDED_LIMIT_INFORMATION
    _fields_ = [("tempos", c.c_int64 * 2), ("LimitFlags", w.DWORD), ("minimo", c.c_size_t), ("maximo", c.c_size_t), ("ativos", w.DWORD), ("afinidade", c.c_size_t),
                ("prioridade", w.DWORD), ("classe", w.DWORD), ("io", c.c_uint64 * 6), ("memoria", c.c_size_t * 4)]


def rodar(comando):
    """Roda o comando na área separada, com a saída aqui, e devolve o código dele."""
    k, u = c.WinDLL("kernel32", use_last_error=True), c.WinDLL("user32", use_last_error=True)
    u.CreateDesktopW.restype, u.CreateDesktopW.argtypes = w.HANDLE, [w.LPCWSTR, c.c_void_p, c.c_void_p, w.DWORD, w.DWORD, c.c_void_p]
    k.CreateJobObjectW.restype, k.CreateJobObjectW.argtypes = w.HANDLE, [c.c_void_p, w.LPCWSTR]
    k.SetInformationJobObject.argtypes = [w.HANDLE, c.c_int, c.c_void_p, w.DWORD]
    k.AssignProcessToJobObject.argtypes = [w.HANDLE, w.HANDLE]
    k.CreateProcessW.argtypes = [w.LPCWSTR, w.LPWSTR, c.c_void_p, c.c_void_p, w.BOOL, w.DWORD, c.c_void_p, w.LPCWSTR, c.c_void_p, c.c_void_p]
    k.WaitForSingleObject.argtypes = [w.HANDLE, w.DWORD]
    k.GetExitCodeProcess.argtypes = [w.HANDLE, c.POINTER(w.DWORD)]
    k.ResumeThread.argtypes = [w.HANDLE]
    k.TerminateProcess.argtypes = [w.HANDLE, w.UINT]
    parar = lambda onde: sys.exit(f"não foi possível usar a área de trabalho separada: {onde}, erro {c.get_last_error()}")

    area, grupo, limites = u.CreateDesktopW(AREA, None, None, 0, 0x10000000, None), k.CreateJobObjectW(None, None), Limites(LimitFlags=0x2000)      # 0x2000: fecha tudo junto
    if not area or not grupo or not k.SetInformationJobObject(grupo, 9, c.byref(limites), c.sizeof(limites)):
        parar("preparar")
    canos = []
    for n, modo in ((0, os.O_RDONLY), (1, os.O_WRONLY), (2, os.O_WRONLY)):
        try:
            h = msvcrt.get_osfhandle(n)
        except OSError:
            h = msvcrt.get_osfhandle(os.open(os.devnull, modo))
        os.set_handle_inheritable(h, True)
        canos.append(h)
    ini, p = Inicio(lpDesktop=f"WinSta0\\{AREA}", dwFlags=0x100, hIn=canos[0], hOut=canos[1], hErr=canos[2]), Processo()
    ini.cb = c.sizeof(ini)
    os.environ[MARCA] = "1"
    sys.stdout.flush()
    if not k.CreateProcessW(None, c.create_unicode_buffer(subprocess.list2cmdline(comando)), None, None, True, 0x4, None, None, c.byref(ini), c.byref(p)):      # 0x4: parado, para entrar no grupo antes
        parar("abrir")
    if not k.AssignProcessToJobObject(grupo, p.hProcess):
        k.TerminateProcess(p.hProcess, 1)
        parar("agrupar")
    k.ResumeThread(p.hThread)
    while k.WaitForSingleObject(p.hProcess, 500) == 0x102:      # de meio em meio segundo, para o Ctrl+C funcionar
        pass
    codigo = w.DWORD()
    k.GetExitCodeProcess(p.hProcess, c.byref(codigo))
    return codigo.value


def esconder():
    if not os.environ.get(MARCA):
        sys.exit(rodar([sys.executable, *sys.orig_argv[1:]]))


if __name__ == "__main__":
    sys.exit(rodar(sys.argv[1:]))
