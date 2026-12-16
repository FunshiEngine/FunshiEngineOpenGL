/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    SPDX-License-Identifier: Apache-2.0
*/
#include "TerminalSessionDetalle.h"

TerminalSession::TerminalSession() : impl_(std::make_unique<Impl>()) {}

TerminalSession::~TerminalSession() { detener(); }

bool TerminalSession::iniciar(const std::string& shell,
                              const std::string& directorio,
                              unsigned columnas, unsigned filas,
                              std::string& error) {
    detener();
    if (shell.empty() || directorio.empty()) {
        error = "La shell y el directorio de trabajo son obligatorios";
        return false;
    }
    std::error_code errorRuta;
    if (!std::filesystem::is_directory(std::filesystem::u8path(directorio), errorRuta)) {
        error = "El directorio del proyecto no está disponible";
        return false;
    }
    columnas = std::max(1u, columnas);
    filas = std::max(1u, filas);

#if defined(_WIN32)
    SECURITY_ATTRIBUTES seguridad{};
    seguridad.nLength = sizeof(seguridad);
    seguridad.bInheritHandle = FALSE;
    HANDLE entradaLectura = INVALID_HANDLE_VALUE;
    HANDLE salidaEscritura = INVALID_HANDLE_VALUE;
    HANDLE entradaEscritura = INVALID_HANDLE_VALUE;
    HANDLE salidaLectura = INVALID_HANDLE_VALUE;
    if (!CreatePipe(&entradaLectura, &entradaEscritura, &seguridad, 0) ||
        !CreatePipe(&salidaLectura, &salidaEscritura, &seguridad, 0)) {
        error = "No se pudieron crear los canales de ConPTY";
        goto fallo_windows;
    }
    SetHandleInformation(entradaEscritura, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(salidaLectura, HANDLE_FLAG_INHERIT, 0);

    {
        const COORD tamano{static_cast<SHORT>(std::min(columnas, 32767u)),
                           static_cast<SHORT>(std::min(filas, 32767u))};
        const HRESULT creado = CreatePseudoConsole(
            tamano, entradaLectura, salidaEscritura, 0,
            &impl_->pseudoconsola);
        if (FAILED(creado)) {
            error = "ConPTY no está disponible en este Windows";
            goto fallo_windows;
        }
    }
    {
        SIZE_T bytesAtributos = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &bytesAtributos);
        std::vector<unsigned char> almacenamiento(bytesAtributos);
        auto* atributos = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(
            almacenamiento.data());
        if (!InitializeProcThreadAttributeList(atributos, 1, 0,
                                              &bytesAtributos)) {
            error = "No se pudo preparar el inicio de la shell ConPTY";
            goto fallo_windows;
        }
        if (!UpdateProcThreadAttribute(
                atributos, 0, PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE,
                impl_->pseudoconsola, sizeof(impl_->pseudoconsola), nullptr,
                nullptr)) {
            DeleteProcThreadAttributeList(atributos);
            error = "No se pudo asociar la shell a ConPTY";
            goto fallo_windows;
        }

        std::wstring ejecutable = convertirAncho(shell);
        if (ejecutable.find_first_of(L"/\\") == std::wstring::npos) {
            std::vector<wchar_t> rutaEjecutable(32768, L'\0');
            const DWORD longitud = SearchPathW(nullptr, ejecutable.c_str(), nullptr,
                                               static_cast<DWORD>(rutaEjecutable.size()),
                                               rutaEjecutable.data(), nullptr);
            if (longitud == 0 || longitud >= rutaEjecutable.size()) {
                error = "No se encontro el ejecutable de la shell";
                DeleteProcThreadAttributeList(atributos);
                goto fallo_windows;
            }
            ejecutable.assign(rutaEjecutable.data(), longitud);
        }
        std::wstring directorioAncho = convertirAncho(directorio);
        std::wstring linea = L"\"" + ejecutable + L"\"";
        if (shell == "cmd.exe") linea += L" /Q";
        else if (shell == "powershell.exe") linea += L" -NoLogo -NoExit";
        else if (shell == "pwsh.exe") linea += L" -NoLogo -NoExit";
        // Construir bloque de entorno Unicode heredado (ordenado por nombre
        // sin distinguir mayusculas, como exige CreateProcessW) garantizando
        // TERM=xterm-256color y COLORTERM=truecolor para TUIs modernas.
        std::vector<wchar_t> bloqueEntorno;
        if (LPWCH rawEnv = GetEnvironmentStringsW()) {
            std::vector<std::wstring> entradas;
            bool tieneTerm = false;
            bool tieneColorTerm = false;
            for (const wchar_t* p = rawEnv; *p != L'\0'; p += wcslen(p) + 1) {
                std::wstring entrada(p);
                auto empiezaIgualI = [&](const wchar_t* prefijo) {
                    const std::size_t n = wcslen(prefijo);
                    return entrada.size() >= n && _wcsnicmp(entrada.c_str(), prefijo, n) == 0;
                };
                if (empiezaIgualI(L"TERM=")) {
                    entrada = L"TERM=xterm-256color";
                    tieneTerm = true;
                } else if (empiezaIgualI(L"COLORTERM=")) {
                    entrada = L"COLORTERM=truecolor";
                    tieneColorTerm = true;
                }
                entradas.push_back(std::move(entrada));
            }
            FreeEnvironmentStringsW(rawEnv);
            if (!tieneTerm) entradas.emplace_back(L"TERM=xterm-256color");
            if (!tieneColorTerm) entradas.emplace_back(L"COLORTERM=truecolor");
            std::sort(entradas.begin(), entradas.end(),
                      [](const std::wstring& a, const std::wstring& b) {
                          auto nombre = [](const std::wstring& s) -> std::wstring {
                              const std::size_t eq = s.find(L'=', s.empty() ? 0 : 1);
                              return eq == std::wstring::npos ? s : s.substr(0, eq);
                          };
                          return _wcsicmp(nombre(a).c_str(), nombre(b).c_str()) < 0;
                      });
            for (const std::wstring& e : entradas) {
                bloqueEntorno.insert(bloqueEntorno.end(), e.begin(), e.end());
                bloqueEntorno.push_back(L'\0');
            }
            bloqueEntorno.push_back(L'\0');
        }
        STARTUPINFOEXW inicio{};
        inicio.StartupInfo.cb = sizeof(inicio);
        // STARTF_USESTDHANDLES con handles nulos evita que la shell herede los
        // pipes redirigidos del proceso padre (p. ej. freopen de logs o CTest)
        // y fuerza que stdin/stdout/stderr se enlacen al ConPTY.
        inicio.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        inicio.StartupInfo.hStdInput = nullptr;
        inicio.StartupInfo.hStdOutput = nullptr;
        inicio.StartupInfo.hStdError = nullptr;
        inicio.lpAttributeList = atributos;
        PROCESS_INFORMATION info{};
        const DWORD flagsCreacion =
            EXTENDED_STARTUPINFO_PRESENT |
            (bloqueEntorno.empty() ? 0 : CREATE_UNICODE_ENVIRONMENT);
        const BOOL iniciado = CreateProcessW(
            nullptr, &linea[0], nullptr, nullptr, FALSE, flagsCreacion,
            bloqueEntorno.empty() ? nullptr : bloqueEntorno.data(),
            directorioAncho.c_str(), &inicio.StartupInfo, &info);
        DeleteProcThreadAttributeList(atributos);
        if (!iniciado) {
            error = "No se pudo iniciar la shell solicitada";
            goto fallo_windows;
        }
        CloseHandle(entradaLectura);
        entradaLectura = INVALID_HANDLE_VALUE;
        CloseHandle(salidaEscritura);
        salidaEscritura = INVALID_HANDLE_VALUE;
        CloseHandle(info.hThread);
        impl_->trabajo = CreateJobObjectW(nullptr, nullptr);
        if (!impl_->trabajo) {
            error = "No se pudo crear el grupo de procesos de la shell";
            TerminateProcess(info.hProcess, 1);
            CloseHandle(info.hProcess);
            goto fallo_windows;
        }
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limites{};
        limites.BasicLimitInformation.LimitFlags =
            JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!SetInformationJobObject(impl_->trabajo,
                                     JobObjectExtendedLimitInformation,
                                     &limites, sizeof(limites)) ||
            !AssignProcessToJobObject(impl_->trabajo, info.hProcess)) {
            error = "No se pudo asociar la shell a su grupo de procesos";
            TerminateProcess(info.hProcess, 1);
            CloseHandle(info.hProcess);
            CloseHandle(impl_->trabajo);
            impl_->trabajo = nullptr;
            goto fallo_windows;
        }
        impl_->proceso = info.hProcess;
    }
    impl_->entrada = entradaEscritura;
    impl_->salidaPipe = salidaLectura;
    impl_->activa.store(true, std::memory_order_release);
    impl_->hiloLectura = std::thread([this, salidaLectura] { impl_->leer(salidaLectura); });
    return true;

fallo_windows:
    if (entradaLectura != INVALID_HANDLE_VALUE) CloseHandle(entradaLectura);
    if (entradaEscritura != INVALID_HANDLE_VALUE) CloseHandle(entradaEscritura);
    if (salidaLectura != INVALID_HANDLE_VALUE) CloseHandle(salidaLectura);
    if (salidaEscritura != INVALID_HANDLE_VALUE) CloseHandle(salidaEscritura);
    if (impl_->pseudoconsola) {
        ClosePseudoConsole(impl_->pseudoconsola);
        impl_->pseudoconsola = nullptr;
    }
    return false;
#else
    ignorarSigpipeUnaVez();
    if (::access(shell.c_str(), X_OK) != 0) {
        error = "La shell seleccionada no está instalada: " + shell;
        return false;
    }
    struct winsize tamano{};
    tamano.ws_col = static_cast<unsigned short>(
        std::min(columnas, static_cast<unsigned>(USHRT_MAX)));
    tamano.ws_row = static_cast<unsigned short>(
        std::min(filas, static_cast<unsigned>(USHRT_MAX)));

    // Usar openpty() + fork() limpio en lugar de forkpty(): en un proceso
    // multihilo (OpenGL, MiniAudio, JVM, watchers) el hijo SOLO puede ejecutar
    // llamadas async-signal-safe, debe cerrar FDs heredados y resetear señales.
    int maestro = -1;
    int esclavo = -1;
    if (::openpty(&maestro, &esclavo, nullptr, nullptr, &tamano) != 0) {
        error = "No se pudo crear el pseudo-terminal: " +
                std::string(std::strerror(errno));
        return false;
    }
    ::fcntl(maestro, F_SETFD, FD_CLOEXEC);
    ::fcntl(esclavo, F_SETFD, FD_CLOEXEC);

    // Preparar argv y envp ANTES de fork() (ninguna asignacion en el hijo).
    std::vector<std::string> entorno;
    bool tieneTerm = false;
    bool tieneColorTerm = false;
    bool tieneLang = false;
    if (environ) {
        for (char** p = environ; *p != nullptr; ++p) {
            std::string e(*p);
            if (e.rfind("TERM=", 0) == 0) {
                e = "TERM=xterm-256color";
                tieneTerm = true;
            } else if (e.rfind("COLORTERM=", 0) == 0) {
                e = "COLORTERM=truecolor";
                tieneColorTerm = true;
            } else if (e.rfind("LANG=", 0) == 0) {
                const std::string val = e.substr(5);
                if (val.empty() || val == "C" || val == "POSIX") {
                    e = "LANG=C.UTF-8";
                }
                tieneLang = true;
            }
            entorno.push_back(std::move(e));
        }
    }
    if (!tieneTerm) entorno.emplace_back("TERM=xterm-256color");
    if (!tieneColorTerm) entorno.emplace_back("COLORTERM=truecolor");
    if (!tieneLang) entorno.emplace_back("LANG=C.UTF-8");

    std::vector<char*> envPtrs;
    envPtrs.reserve(entorno.size() + 1);
    for (std::string& e : entorno) envPtrs.push_back(&e[0]);
    envPtrs.push_back(nullptr);

    std::string shellCopia = shell;
    std::string flagInteractivo = "-i";
    std::string dirCopia = directorio;
    char* argumentos[] = {&shellCopia[0], &flagInteractivo[0], nullptr};

    const long maxFdSistema = ::sysconf(_SC_OPEN_MAX);
    const int limiteFd = (maxFdSistema > 3 && maxFdSistema < 65536)
                             ? static_cast<int>(maxFdSistema)
                             : 4096;

    const pid_t hijo = ::fork();
    if (hijo < 0) {
        const int errFork = errno;
        ::close(maestro);
        ::close(esclavo);
        error = "No se pudo crear el proceso de shell: " +
                std::string(std::strerror(errFork));
        return false;
    }
    if (hijo == 0) {
        // Solo llamadas async-signal-safe a partir de aqui.
        const int senales[] = {SIGPIPE, SIGINT, SIGQUIT, SIGTSTP, SIGTTIN,
                               SIGTTOU, SIGHUP, SIGCHLD, SIGTERM};
        for (int s : senales) std::signal(s, SIG_DFL);

        ::setsid();
        ::ioctl(esclavo, TIOCSCTTY, 0);
        ::dup2(esclavo, STDIN_FILENO);
        ::dup2(esclavo, STDOUT_FILENO);
        ::dup2(esclavo, STDERR_FILENO);
        if (esclavo > STDERR_FILENO) ::close(esclavo);
        if (maestro > STDERR_FILENO) ::close(maestro);

        // Cerrar todos los FDs heredados del motor (GPU/X11/Audio/Sockets/etc.).
        bool cerradosConRange = false;
#if defined(SYS_close_range)
        if (::syscall(SYS_close_range, 3u, ~0u, 0u) == 0) {
            cerradosConRange = true;
        }
#endif
        if (!cerradosConRange) {
            for (int fd = 3; fd < limiteFd; ++fd) ::close(fd);
        }

        if (::chdir(dirCopia.c_str()) != 0) _exit(126);
        ::execve(argumentos[0], argumentos, envPtrs.data());
        static constexpr char mensaje[] =
            "No se pudo iniciar la shell seleccionada\n";
        const ssize_t ignorado = ::write(STDERR_FILENO, mensaje, sizeof(mensaje) - 1);
        (void)ignorado;
        _exit(127);
    }

    ::close(esclavo);
    const int banderas = ::fcntl(maestro, F_GETFL, 0);
    if (banderas >= 0) ::fcntl(maestro, F_SETFL, banderas | O_NONBLOCK);
    {
        std::lock_guard<std::mutex> lock(impl_->mutexControl);
        impl_->terminal = maestro;
        impl_->proceso = hijo;
    }
    impl_->parada.store(false, std::memory_order_release);
    impl_->lecturaTerminada.store(false, std::memory_order_release);
    impl_->hijoReapeado.store(false, std::memory_order_release);
    impl_->activa.store(true, std::memory_order_release);
    impl_->hiloLectura = std::thread([this, maestro, hijo] { impl_->leer(maestro, hijo); });
    return true;
#endif
}
