/* Quando o jogo cai: o que aconteceu vai para o registro e um retrato do processo (queda-*.dmp, so as pilhas) fica na mesma pasta. Tudo e feito
 * por uma thread que ja existe desde o comeco, porque a que caiu pode estar sem pilha. Os 3 retratos mais novos ficam. */
#include <csignal>
#include <dbghelp.h>
namespace d3queda {
static HANDLE vai = nullptr, foi = nullptr; static EXCEPTION_POINTERS* ep = nullptr; static DWORD quem = 0; static std::atomic<bool> uma{false};
static std::filesystem::path pasta;
static decltype(&MiniDumpWriteDump) grava = nullptr;
static DWORD WINAPI espera(LPVOID)
{
    WaitForSingleObject(vai, INFINITE);
    SYSTEMTIME t; GetLocalTime(&t); wchar_t n[64]; swprintf(n, 64, L"queda-%04d%02d%02d-%02d%02d%02d.dmp", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    const EXCEPTION_RECORD* r = ep ? ep->ExceptionRecord : nullptr; char onde[MAX_PATH] = "?"; HMODULE m = nullptr;
    if (r && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)r->ExceptionAddress, &m)) GetModuleFileNameA(m, onde, sizeof onde);
    fprintf(stderr, "ERROR: o jogo caiu: codigo %08lX em %s+0x%llX, thread %lu, retrato %ls\n", r ? r->ExceptionCode : 0xC0000409ul, onde,
            r ? (unsigned long long)((uintptr_t)r->ExceptionAddress - (uintptr_t)m) : 0ull, quem, n);
    bool ok = false; const std::filesystem::path p = pasta / n;
    if (grava) {
        const HANDLE f = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f != INVALID_HANDLE_VALUE) {
            MINIDUMP_EXCEPTION_INFORMATION e{quem, ep, FALSE};
            ok = grava(GetCurrentProcess(), GetCurrentProcessId(), f, (MINIDUMP_TYPE)(MiniDumpNormal | MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules), ep ? &e : nullptr, nullptr, nullptr);
            CloseHandle(f); if (!ok) DeleteFileW(p.c_str());
        }
    }
    const std::wstring aviso = L"O jogo fechou por causa de um erro. O registro ficou em:\n" + pasta.wstring() + L"\n\nThe game closed because of an error. The report is in the folder above.";
    MessageBoxW(nullptr, aviso.c_str(), L"Disgaea 3", MB_OK | MB_ICONERROR | MB_SETFOREGROUND | MB_TOPMOST);
    SetEvent(foi); return 0;
}
static void avisa(EXCEPTION_POINTERS* e)
{
    if (uma.exchange(true)) { Sleep(INFINITE); return; }                /* outra thread caiu junto: a primeira conta */
    ep = e; quem = GetCurrentThreadId(); SetEvent(vai); WaitForSingleObject(foi, INFINITE);
}
static LONG WINAPI filtro(EXCEPTION_POINTERS* e) { avisa(e); return EXCEPTION_EXECUTE_HANDLER; }
/* Sem pilha o filtro de cima nem chega a rodar; este vem antes e quase nao usa. */
static LONG WINAPI sem_pilha(EXCEPTION_POINTERS* e) { if (e->ExceptionRecord->ExceptionCode == EXCEPTION_STACK_OVERFLOW) avisa(e); return EXCEPTION_CONTINUE_SEARCH; }
static void abortou(int) { avisa(nullptr); TerminateProcess(GetCurrentProcess(), 3); }
/* O ps3_stdio do SDK entra depois e chama estes dois. */
static void liga(const std::filesystem::path& onde)
{
    std::error_code ec; std::vector<std::filesystem::path> v; pasta = onde;
    for (const auto& e : std::filesystem::directory_iterator(onde, ec)) if (e.path().extension() == L".dmp" && e.path().filename().wstring().rfind(L"queda-", 0) == 0) v.push_back(e.path());
    std::sort(v.rbegin(), v.rend()); for (size_t i = 2; i < v.size(); i++) std::filesystem::remove(v[i], ec);
    if (HMODULE d = LoadLibraryW(L"dbghelp.dll")) grava = reinterpret_cast<decltype(grava)>(reinterpret_cast<void*>(GetProcAddress(d, "MiniDumpWriteDump")));
    vai = CreateEventW(nullptr, TRUE, FALSE, nullptr); foi = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    const HANDLE t = vai && foi ? CreateThread(nullptr, 0, espera, nullptr, 0, nullptr) : nullptr; if (!t) return;
    CloseHandle(t); SetUnhandledExceptionFilter(filtro); AddVectoredExceptionHandler(1, sem_pilha); signal(SIGABRT, abortou);
}
}
