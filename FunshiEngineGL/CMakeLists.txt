cmake_minimum_required(VERSION 3.15)

# Versión del producto, fuente ÚNICA: alimenta la de project() y el recurso
# VERSIONINFO del .exe de Windows (packaging/icon/app.rc.in). Es una variable de
# caché para que se pueda sobreescribir al configurar (-DFUNSHI_VERSION=1.2.3),
# que es lo que hace el workflow al publicar: así el número del .exe y el del
# instalador salen del mismo tag, en vez de dos números escritos a mano que
# nadie sincroniza.
set(FUNSHI_VERSION "0.6.44" CACHE STRING "Versión del producto (X.Y.Z)")
# C y CXX: el proyecto es C++, pero las distribuciones de CEF (cef_variables.cmake)
# corren CHECK_C_COMPILER_FLAG en configure y CMake exige el lenguaje habilitado.
project(FunshiEngineGL VERSION ${FUNSHI_VERSION} LANGUAGES C CXX)
message(STATUS "FunshiEngineGL ${PROJECT_VERSION} (FUNSHI_VERSION=${FUNSHI_VERSION})")
# Sustituciones de configure_file para el .rc: el icono se referencia relativo
# al .rc (se copia al build), la version se lleva a comas (1,2,3,0).
set(FUNSHI_APP_ICON "app.ico")
string(REPLACE "." "," FUNSHI_VERSION_COMMA "${FUNSHI_VERSION}")
set(FUNSHI_VERSION_COMMA "${FUNSHI_VERSION_COMMA},0")

# Versión del motor compilada en los binarios (además de la de caché de
# CMake). El sistema de mods la lee desde código para validar el campo
# versionMotor del manifiesto, que expresa un rango contra esta versión;
# por eso tiene que existir en tiempo de compilación.
# Va en una cabecera generada (FUNSHI_VERSION_STR en VersionMotor.h) y no en
# una definición de compilación: una definición entra en la línea de TODOS los
# archivos y cada cambio de versión recompilaba el motor entero (y vaciaba la
# caché de compilación del CI). configure_file no reescribe la cabecera si no
# cambió. El directorio se agrega a todo este CMakeLists (lo ven también las
# pruebas que compilan esos .cpp sueltos) y va PUBLIC en las bibliotecas que la
# usan, para quien las consume con add_subdirectory (CLI, juego exportado).
set(FUNSHI_GENERADO_DIR "${CMAKE_CURRENT_BINARY_DIR}/generado")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/src/VersionMotor.h.in"
               "${FUNSHI_GENERADO_DIR}/VersionMotor.h" @ONLY)
include_directories("${FUNSHI_GENERADO_DIR}")
# Guardia: un archivo que usa FUNSHI_VERSION_STR sin incluir la cabecera caería
# en silencio a su valor de reserva ("0.0.0").
file(GLOB_RECURSE _funshi_fuentes_version
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h")
foreach(_fuente IN LISTS _funshi_fuentes_version)
    # Uso en codigo: la macro sin "/" antes en la linea (excluye comentarios).
    file(STRINGS "${_fuente}" _usa REGEX "^[^/]*FUNSHI_VERSION_STR")
    if(_usa)
        file(STRINGS "${_fuente}" _incluye REGEX "#include \"VersionMotor.h\"")
        if(NOT _incluye)
            message(FATAL_ERROR "${_fuente} usa FUNSHI_VERSION_STR sin #include \"VersionMotor.h\"")
        endif()
    endif()
endforeach()

# Configuración básica
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# El class-key (class o struct) con el que se declara un tipo forma parte del
# nombre del simbolo en MSVC: si un header adelanta "class Mesh" y otro define
# "struct Mesh", cada unidad de compilacion genera un simbolo distinto y el
# enlazado falla con LNK2019 aunque el codigo sea identico. GCC y Clang
# ignoran el class-key (por eso el fallo solo se ve al compilar con MSVC) pero
# avisan del desajuste: GCC con -Wmismatched-tags y MSVC con C4099, que sale
# en el nivel de aviso 4. El aviso se convierte en error, con lo que la
# inconsistencia aparece al compilar y no al publicar el instalador.
include(CheckCXXCompilerFlag)
if(MSVC)
    check_cxx_compiler_flag("/we4099" FUNSHI_AVISO_CLASS_KEY)
    if(FUNSHI_AVISO_CLASS_KEY)
        add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/we4099>)
    endif()
else()
    check_cxx_compiler_flag("-Werror=mismatched-tags" FUNSHI_AVISO_CLASS_KEY)
    if(FUNSHI_AVISO_CLASS_KEY)
        add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Werror=mismatched-tags>)
    endif()
endif()

# Localizacion/Textos.inc guarda los textos del editor en UTF-8 (tildes, enie,
# signos de apertura). GCC y Clang leen y generan UTF-8 por defecto; MSVC usa la
# pagina de codigos del sistema salvo que se le pida /utf-8.
if(MSVC)
    add_compile_options(/utf-8)
endif()

# El generador de Visual Studio compila los archivos de cada proyecto de a uno
# salvo que se pida /MP (Ninja ya reparte los archivos entre los nucleos).
option(FUNSHI_MSVC_MP "Compilar en paralelo con /MP (generador de Visual Studio)" ON)
if(MSVC AND FUNSHI_MSVC_MP AND CMAKE_GENERATOR MATCHES "Visual Studio")
    add_compile_options(/MP)
endif()

# Runtime de C++ de MSVC (CMP0091): el engine y las .dll de script que compila
# en runtime tienen que usar el MISMO CRT. Los SerializeField cruzan la frontera
# de la .dll con std::string, std::vector y std::function: la memoria se aloca
# en un modulo y se libera en el otro, y cada CRT estatico (/MT) trae su propio
# heap (liberar memoria del otro corrompe el heap y el motor muere). Se declara
# explicito para que el contrato sea visible en el build y no un default
# implicito de CMake. En Debug el runtime es /MDd, y FUNSHI_CXX_RUNTIME_FLAG
# hornea ese mismo valor para la linea de compilacion del script.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
set(FUNSHI_CXX_RUNTIME_FLAG "$<IF:$<CONFIG:Debug>,/MDd,/MD>")

# Configuración de rutas. CMAKE_CURRENT_SOURCE_DIR, no CMAKE_SOURCE_DIR: la
# raiz del engine se consumio tambien via add_subdirectory (el exportador de
# juegos), y ahi CMAKE_SOURCE_DIR es el proyecto temporal, no este directorio.
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Búsqueda de archivos fuente
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${SRC_DIR}/*.cpp ${SRC_DIR}/*.c)
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS ${SRC_DIR}/*.h ${SRC_DIR}/*.hpp)

# Las herramientas de proyecto y diagnóstico se comparten entre el editor y
# Funshi CLI. Estas bibliotecas no dependen de la GUI ni de la pila gráfica.
list(REMOVE_ITEM SOURCES
    ${SRC_DIR}/Configuracion/ProjectManager.cpp
    ${SRC_DIR}/Configuracion/Proyecto/ArchivoProyecto.cpp
    ${SRC_DIR}/Configuracion/Proyecto/ImportarProyecto.cpp
    ${SRC_DIR}/Configuracion/Proyecto/RegistroProyectos.cpp
    ${SRC_DIR}/Configuracion/ProjectPaths.cpp
    ${SRC_DIR}/Configuracion/UbicacionMotor.cpp
    ${SRC_DIR}/Diagnosticos/RegistroDiagnosticos.cpp
    ${SRC_DIR}/Diagnosticos/EscritorDiagnosticos.cpp
    ${SRC_DIR}/ExcepcionesCPP/RuntimeException.cpp)
# El backend CEF exige C++20 (headers de CEF) y el motor compila en C++17, asi
# que vive en su propia unidad/target (funshi_webui_cef) y no entra en la GLOB.
list(REMOVE_ITEM SOURCES ${SRC_DIR}/WebUI/BackendCef.cpp)
# ImGuiColorTextEdit (vendoriado en External/, MIT): el editor de texto y
# scripts del editor (GUI/EditorTexto). Codigo de terceros sin cambios.
list(APPEND SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/External/ImGuiColorTextEdit/TextEditor.cpp)
# Textos en varios idiomas (Localizacion): puro, sin GUI. Lo usan la
# configuracion (migra el idioma guardado) y los menus, asi que viaja con el
# nucleo de proyecto y llega a todo target que enlace project/diagnostics core.
file(GLOB_RECURSE FUNSHI_LOCALIZACION_SOURCES CONFIGURE_DEPENDS
    ${SRC_DIR}/Localizacion/*.cpp)
list(REMOVE_ITEM SOURCES ${FUNSHI_LOCALIZACION_SOURCES})
add_library(funshi_localizacion STATIC ${FUNSHI_LOCALIZACION_SOURCES})
target_include_directories(funshi_localizacion PUBLIC ${SRC_DIR})
add_library(funshi_project_core STATIC
    ${SRC_DIR}/Configuracion/ProjectManager.cpp
    ${SRC_DIR}/Configuracion/Proyecto/ArchivoProyecto.cpp
    ${SRC_DIR}/Configuracion/Proyecto/ImportarProyecto.cpp
    ${SRC_DIR}/Configuracion/Proyecto/RegistroProyectos.cpp
    ${SRC_DIR}/Configuracion/ProjectPaths.cpp
    ${SRC_DIR}/Configuracion/UbicacionMotor.cpp)
target_include_directories(funshi_project_core PUBLIC ${SRC_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/External "${FUNSHI_GENERADO_DIR}")
target_link_libraries(funshi_project_core PUBLIC funshi_localizacion)

add_library(funshi_diagnostics_core STATIC
    ${SRC_DIR}/Diagnosticos/RegistroDiagnosticos.cpp
    ${SRC_DIR}/Diagnosticos/EscritorDiagnosticos.cpp
    ${SRC_DIR}/ExcepcionesCPP/RuntimeException.cpp)
target_include_directories(funshi_diagnostics_core
    PUBLIC ${SRC_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/External)
target_link_libraries(funshi_diagnostics_core PUBLIC funshi_project_core)
if(WIN32)
    target_link_libraries(funshi_diagnostics_core PUBLIC dbghelp)
else()
    target_link_libraries(funshi_diagnostics_core PUBLIC ${CMAKE_DL_LIBS})
endif()

# miniz (vendoriado en External/miniz): biblioteca ZIP en C, sin dependencias.
# La comparten la libreria del motor (sistema de mods) y los targets de test
# headless que corren con BUILD_ENGINE=OFF. Se expone el directorio External
# para incluirla como <miniz/miniz.h>, igual que nlohmann/json.
add_library(funshi_miniz STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/External/miniz/miniz.c
    ${CMAKE_CURRENT_SOURCE_DIR}/External/miniz/miniz_tdef.c
    ${CMAKE_CURRENT_SOURCE_DIR}/External/miniz/miniz_tinfl.c
    ${CMAKE_CURRENT_SOURCE_DIR}/External/miniz/miniz_zip.c)
target_include_directories(funshi_miniz PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/External)

# stb_image (vendoriado en External/stb_image): decodificador de imagenes. Su
# implementacion va en una biblioteca propia (fuera de src/) para que ningun
# modulo sea dueno de la libreria de terceros: la usan el motor y
# FunshiEngineAssets, que la enlaza despues del motor.
add_library(funshi_stb STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/External/stb_image/stb_image_impl.cpp)
target_include_directories(funshi_stb PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/External)

# FunshiEngineAssets (submodulo en External/FunshiEngineAssets): formato .ftern
# y generador procedural de terrenos. Es el mismo codigo que usan la CLI y la
# herramienta FunshiAssets, asi el motor no tiene un lector propio.
#   git submodule update --init
# Sin el submodulo se descarga el mismo commit (necesita red). Si un proyecto
# padre (la CLI) ya lo agrego, se reutiliza su target.
# stb_image ya lo compila el motor (External/stb_image): no se duplica.
if(NOT TARGET funshi_assets)
    set(FUNSHI_ASSETS_BUNDLE_STB_IMPL OFF)
    set(FUNSHI_ASSETS_BUILD_CLI OFF)
    set(FUNSHI_ASSETS_BUILD_TESTS OFF)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/External/FunshiEngineAssets/CMakeLists.txt")
        add_subdirectory(External/FunshiEngineAssets EXCLUDE_FROM_ALL)
    else()
        include(FetchContent)
        FetchContent_Declare(funshi_assets
            GIT_REPOSITORY https://github.com/FunshiEngine/FunshiEngineAssets.git
            GIT_TAG 56a948521e325220dc0d84068d49073696b12a6f)
        FetchContent_MakeAvailable(funshi_assets)
    endif()
    target_link_libraries(funshi_assets PUBLIC funshi_stb)
endif()

# FunshiEngineSceneSerialization (submodulo en
# External/FunshiEngineSceneSerialization): el formato de escena (indice,
# ObjectN<id>.db, manifiesto y .prefab) sin runtime. La comparten el motor y el
# MCP, asi los dos leen y escriben los mismos bytes. Usa el nlohmann/json
# vendoriado en External. Sin el submodulo se descarga el mismo commit.
if(NOT TARGET funshi_escena)
    set(FUNSHI_ESCENA_TESTS OFF)
    set(FUNSHI_ESCENA_NLOHMANN_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/External" CACHE PATH
        "nlohmann/json para FunshiEngineSceneSerialization")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/External/FunshiEngineSceneSerialization/CMakeLists.txt")
        add_subdirectory(External/FunshiEngineSceneSerialization EXCLUDE_FROM_ALL)
    else()
        include(FetchContent)
        FetchContent_Declare(funshi_escena
            GIT_REPOSITORY https://github.com/FunshiEngine/FunshiEngineSceneSerialization.git
            GIT_TAG 3b1a13f70f747d3b096493972bab98b668aae5dd)
        FetchContent_MakeAvailable(funshi_escena)
    endif()
endif()



# El motor se compila como libreria estatica (funshi_engine) y el ejecutable
# solo aporta el punto de entrada (main.cpp). Asi el engine es reutilizable
# (tests, herramientas, otros front-ends) sin recompilar todo. CI puede compilar
# SOLO las pruebas headless con BUILD_ENGINE=OFF.
option(BUILD_ENGINE "Build engine library and executable" ON)

# Pruebas headless. Hay tests necesarios y tests no necesarios: los
# necesarios se versionan en <repo>/tests y son los que corre la CI de GitHub;
# los no necesarios viven en <repo>/.local/tests (ignorado por git) y se usan
# en local para verificar el codigo producido. Los targets locales solo se
# definen si su carpeta existe, asi un checkout limpio configura igual.
# Se definen ANTES de if(BUILD_ENGINE): la CI configura los tests headless con
# BUILD_ENGINE=OFF y dentro del bloque la variable quedaba vacia.
set(FUNSHI_TESTS_CI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../tests" CACHE PATH
    "Tests versionados (los que corre la CI)")
set(FUNSHI_TESTS_LOCAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.local/tests" CACHE PATH
    "Tests locales no versionados")
if(EXISTS "${FUNSHI_TESTS_LOCAL_DIR}")
    set(FUNSHI_TESTS_LOCALES ON)
else()
    set(FUNSHI_TESTS_LOCALES OFF)
    message(STATUS "Sin ${FUNSHI_TESTS_LOCAL_DIR}: solo se definen los tests de la CI")
endif()
# Soporte de scripts Java via JNI: requiere JDK en tiempo de build para jni.h.
# El JVM en runtime se carga dinamicamente solo si hay una escena con .java.
# Por defecto ON: si el build encuentra el JDK se habilita solo, si no, el
# backend Java se omite sin romper la compilacion de nada.
option(FUNSHI_JAVA "Soporte de scripts Java via JNI (requiere JDK en build)" ON)
# Soporte de interfaces de juego web (HUD en HTML/CSS/JS). El contrato
# (IWebUIBackend) y el backend nulo se compilan siempre; esta opcion habilita los
# backends web reales (p. ej. CEF) cuando el motor se enlaza con sus
# dependencias. Sin ningun backend real el runtime cae al nulo y no dibuja nada.
option(FUNSHI_WEBUI "Soporte de interfaces web (backend CEF)" ON)
# Soporte de backend CEF concreto (consume distribucion CEF descargada en
# configure). Requiere FUNSHI_WEBUI=ON.
option(FUNSHI_CEF "Compilar backend CEF real" OFF)
# Build runtime-only: solo la libreria del motor, sin ejecutable del editor ni
# objetivos de prueba. Lo usa el exportador de juegos para compilar el binario
# standalone (add_subdirectory de la raiz del engine con esta opcion FORZADA).
option(BUILD_RUNTIME "Construir solo la libreria del motor (sin editor ni pruebas)" OFF)

# Carpeta temporal propia para una suite. Las que compilan scripts JVM guardan
# la cache en $TEMP/funshi_scripts: con la misma carpeta se pisaban y ctest
# tenia que correrlas de a una (en Windows, una cadena de ~60 s). Cada una
# recibe la suya y corren en paralelo.
function(funshi_temp_propio prueba)
    set(dir "${CMAKE_BINARY_DIR}/temp-pruebas/${prueba}")
    file(MAKE_DIRECTORY "${dir}")
    file(TO_NATIVE_PATH "${dir}" dir_nativo)
    set_property(TEST ${prueba} APPEND PROPERTY ENVIRONMENT
        "TMPDIR=${dir_nativo}" "TEMP=${dir_nativo}" "TMP=${dir_nativo}")
endfunction()

if(BUILD_ENGINE)
    # main.cpp, main_juego.cpp y los entry points Android son puntos de entrada,
    # no parte de la libreria estatica funshi_engine.
    list(REMOVE_ITEM SOURCES ${SRC_DIR}/main.cpp
        ${SRC_DIR}/MainArranque.cpp ${SRC_DIR}/MainGUI.cpp ${SRC_DIR}/MainBucle.cpp
        ${SRC_DIR}/Runtime/main_juego.cpp
        ${SRC_DIR}/Runtime/Android/MainAndroid.cpp
        ${SRC_DIR}/Runtime/Android/GestorAssetsAndroid.cpp)
    if(ANDROID)
        # En Android el binario es el runtime del juego (GameActivity + GLES 3.0);
        # el input de editor GLFW y el backend ImGui GLFW no se compilan.
        file(GLOB FUNSHI_ANDROID_EXCLUIR
            ${SRC_DIR}/Input/EditorInput*.cpp
            ${SRC_DIR}/ImGui/imgui_impl_glfw.cpp
            ${SRC_DIR}/ImGui/backends/imgui_impl_glfw.cpp)
        list(REMOVE_ITEM SOURCES ${FUNSHI_ANDROID_EXCLUIR})
    endif()

    # El backend Java se compila cuando FUNSHI_JAVA=ON y hay JDK disponible.
    # Debe ir en la libreria principal (funshi_engine) para que los juegos
    # exportados tengan soporte de scripts Java. El target scripts-java-tests
    # lo compila aparte solo para los tests de CI.
    if(FUNSHI_JAVA)
        if(NOT Java_JAVAC_EXECUTABLE)
            # Sin JDK: quitamos BackendJava.cpp y BackendKotlin.cpp para que no falle la
            # compilacion (no hay jni.h).
            list(REMOVE_ITEM SOURCES ${SRC_DIR}/Behaviour/Backends/BackendJava.cpp)
            list(REMOVE_ITEM SOURCES ${SRC_DIR}/Behaviour/Backends/BackendKotlin.cpp)
        endif()
    else()
        # FUNSHI_JAVA=OFF: BackendJava.cpp y BackendKotlin.cpp no son necesarios
        list(REMOVE_ITEM SOURCES ${SRC_DIR}/Behaviour/Backends/BackendJava.cpp)
        list(REMOVE_ITEM SOURCES ${SRC_DIR}/Behaviour/Backends/BackendKotlin.cpp)
    endif()

    add_library(funshi_engine STATIC ${SOURCES} ${HEADERS})
    target_link_libraries(funshi_engine PUBLIC
        funshi_project_core funshi_diagnostics_core funshi_miniz
        FunshiEngine::Assets funshi_stb funshi::escena)

    if(NOT BUILD_RUNTIME)
    # Ejecutable principal (solo el entry point).
    # Punto de entrada del editor: main.cpp y sus fases (MainDetalle.h).
    add_executable(${PROJECT_NAME} ${SRC_DIR}/main.cpp ${SRC_DIR}/MainArranque.cpp
        ${SRC_DIR}/MainGUI.cpp ${SRC_DIR}/MainBucle.cpp)
    target_link_libraries(${PROJECT_NAME} PRIVATE funshi_engine)
    # En Windows el binario es GUI (sin consola): WinMain arma argc/argv desde
    # GetCommandLineW y delega en el arranque comun, y la salida va al log, asi
    # no se abre ninguna terminal. En Linux no tiene efecto.
    if(WIN32)
        target_link_libraries(${PROJECT_NAME} PRIVATE shell32)
        # Recurso Windows del ejecutable: icono (app.ico) + bloque VERSIONINFO
        # con CompanyName/ProductVersion. El .rc se genera por configure_file
        # al directorio de build (junto a una copia del .ico) y el compilador de
        # recursos de MSVC/MinGW lo enlaza al .exe.
        configure_file(
            ${CMAKE_SOURCE_DIR}/packaging/icon/app.rc.in
            ${CMAKE_BINARY_DIR}/FunshiEngineGL.rc @ONLY)
        file(COPY ${CMAKE_SOURCE_DIR}/packaging/icon/app.ico
             DESTINATION ${CMAKE_BINARY_DIR})
        target_sources(${PROJECT_NAME} PRIVATE
            ${CMAKE_BINARY_DIR}/FunshiEngineGL.rc)
    endif()
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    # Windows con MinGW (MSYS2): las DLL del compilador y de las bibliotecas
    # de pacman (assimp, glfw, bullet y las que ellas cargan) viven en el bin
    # del compilador y sin ellas el editor solo arranca desde la terminal de
    # MSYS2. Despues de cada compilacion se copian junto al .exe las que el
    # ejecutable importa, siguiendo las dependencias de cada DLL. MSVC/vcpkg
    # ya las deja junto al .exe (applocal) y no lo necesita.
    if(WIN32 AND MINGW)
        get_filename_component(FUNSHI_BIN_COMPILADOR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND}
                    -DEJECUTABLE=$<TARGET_FILE:${PROJECT_NAME}>
                    -DDESTINO=$<TARGET_FILE_DIR:${PROJECT_NAME}>
                    -DDIRECTORIOS=${FUNSHI_BIN_COMPILADOR}
                    -DOBJDUMP=${CMAKE_OBJDUMP}
                    -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/CopiarDependenciasMinGW.cmake
            COMMENT "Copiando las DLL de MinGW junto a ${PROJECT_NAME}"
            VERBATIM)
    endif()
    endif() # NOT BUILD_RUNTIME (sin ejecutable del editor)
    target_include_directories(funshi_engine PUBLIC ${SRC_DIR})
    target_compile_definitions(funshi_engine PUBLIC GLM_ENABLE_EXPERIMENTAL)

    if(FUNSHI_WEBUI)
        target_compile_definitions(funshi_engine PUBLIC FUNSHI_WEBUI)
    endif()

    # --- Backend CEF ----------------------------------------------------------
    # Solo con FUNSHI_CEF=ON se descarga la distribución (~657 MB) y se
    # compila funshi_webui_cef (C++20). Con FUNSHI_WEBUI=ON pero FUNSHI_CEF=OFF
    # el motor compila sin CEF y el runtime cae al backend nulo.
    if(FUNSHI_CEF AND FUNSHI_WEBUI)
        if(WIN32)
            set(CEF_PLATFORM "windows64")
        else()
            set(CEF_PLATFORM "linux64")
        endif()
        set(CEF_VERSION "154.0.34+g14c5a08+chromium-154.0.8037.98")
        set(CEF_PKG "cef_binary_${CEF_VERSION}_${CEF_PLATFORM}.tar.bz2")
        # SHA1 pineado de la distribución Linux (sonda CEF OSR). En Windows
        # todavía no hay pin verificado: se descarga sin EXPECTED_HASH y se
        # avisa en el log de configure hasta pinarlo.
        set(CEF_SHA1 "d0a822afcf769371e961344b64f5a461066b6a0f")
        # La distribución vive bajo el build dir, no en el source: no contamina
        # el árbol ni el estado de git (ver .gitignore: .cef/, .cef_cache/).
        if(DEFINED FUNSHI_CEF_CACHE_DIR AND NOT "${FUNSHI_CEF_CACHE_DIR}" STREQUAL "")
            set(CEF_CACHE_DIR "${FUNSHI_CEF_CACHE_DIR}")
        else()
            set(CEF_CACHE_DIR "${CMAKE_BINARY_DIR}/cef_cache")
        endif()
        set(CEF_SRC_DIR "${CMAKE_BINARY_DIR}/cef")
        if(NOT EXISTS "${CEF_CACHE_DIR}")
            file(MAKE_DIRECTORY "${CEF_CACHE_DIR}")
        endif()
        if(NOT EXISTS "${CEF_SRC_DIR}")
            file(MAKE_DIRECTORY "${CEF_SRC_DIR}")
        endif()
        set(CEF_TAR "${CEF_CACHE_DIR}/${CEF_PKG}")
        if(NOT EXISTS "${CEF_TAR}")
            message(STATUS "Descargando CEF ${CEF_VERSION}...")
            if(WIN32)
                message(WARNING "CEF Windows sin SHA1 pineado: descarga sin "
                    "verificacion hasta pinarlo.")
                file(DOWNLOAD
                    "https://cef-builds.spotifycdn.com/${CEF_PKG}"
                    "${CEF_TAR}"
                    SHOW_PROGRESS)
            else()
                file(DOWNLOAD
                    "https://cef-builds.spotifycdn.com/${CEF_PKG}"
                    "${CEF_TAR}"
                    EXPECTED_HASH SHA1=${CEF_SHA1}
                    SHOW_PROGRESS)
            endif()
        endif()
        set(CEF_ROOT "${CEF_SRC_DIR}/cef_binary_${CEF_VERSION}_${CEF_PLATFORM}")
        if(NOT EXISTS "${CEF_ROOT}/include/cef_app.h")
            message(STATUS "Descomprimiendo CEF en ${CEF_SRC_DIR}...")
            execute_process(
                COMMAND ${CMAKE_COMMAND} -E tar xjf "${CEF_TAR}"
                WORKING_DIRECTORY "${CEF_SRC_DIR}"
                RESULT_VARIABLE TAR_RES
            )
            if(NOT TAR_RES EQUAL 0)
                message(FATAL_ERROR "No se pudo descomprimir ${CEF_TAR}")
            endif()
        endif()
        if(EXISTS "${CEF_ROOT}/cmake")
            set(CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH};${CEF_ROOT}/cmake")
            find_package(CEF REQUIRED)
            # Solo el wrapper (cef_variables fija CEF_LIBCEF_DLL_WRAPPER_PATH a
            # <distro>/libcef_dll). NO se agrega el CMakeLists raiz de la
            # distribucion: ese raiz tambien agrega cefsimple/cefclient/ceftests,
            # que son muestras de CEF compiladas con -Werror y no compilan con el
            # GCC actual (-Werror=self-move); el motor solo necesita el wrapper.
            add_subdirectory("${CEF_LIBCEF_DLL_WRAPPER_PATH}" libcef_dll_wrapper)
            if(OS_LINUX)
                ADD_LOGICAL_TARGET("libcef_lib" "${CEF_LIB_DEBUG}" "${CEF_LIB_RELEASE}")
            endif()
            add_library(funshi_webui_cef STATIC ${SRC_DIR}/WebUI/BackendCef.cpp)
            set_target_properties(funshi_webui_cef PROPERTIES
                CXX_STANDARD 20
                CXX_STANDARD_REQUIRED ON
                CXX_EXTENSIONS OFF)
            target_include_directories(funshi_webui_cef PRIVATE
                ${SRC_DIR}
                ${CEF_ROOT}
                ${CMAKE_CURRENT_SOURCE_DIR}/External)
            add_dependencies(funshi_webui_cef libcef_dll_wrapper)
            # Orden de enlace estatico: primero el consumidor (wrapper), despues
            # el proveedor (libcef.so). Al reves, GNU ld no rescane libcef.so y
            # el wrapper queda con cef_string_* sin resolver.
            target_link_libraries(funshi_webui_cef PRIVATE
                libcef_dll_wrapper
                libcef_lib
                ${CEF_STANDARD_LIBS})
            if(WIN32)
                target_compile_definitions(funshi_webui_cef PRIVATE _HAS_STD_BYTE=0)
            endif()
            target_compile_definitions(funshi_engine PUBLIC FUNSHI_CEF)
            target_link_libraries(funshi_engine PRIVATE funshi_webui_cef)
            if(NOT BUILD_RUNTIME AND TARGET ${PROJECT_NAME})
                target_link_libraries(${PROJECT_NAME} PRIVATE funshi_webui_cef)
            endif()
            message(STATUS "CEF ${CEF_VERSION} habilitado (funshi_webui_cef C++20).")
            # El runtime de CEF (libcef + recursos) debe estar junto al
            # ejecutable: CefInitialize los resuelve contra el dir del binario.
            # Sin esta copia, inicializar() falla fuera del árbol de la sonda.
            if(NOT BUILD_RUNTIME AND TARGET ${PROJECT_NAME})
                if(UNIX)
                    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Release/libcef.so"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/libcef.so"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Resources/chrome_100_percent.pak"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/chrome_100_percent.pak"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Resources/chrome_200_percent.pak"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/chrome_200_percent.pak"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Resources/resources.pak"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resources.pak"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Resources/icudtl.dat"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/icudtl.dat"
                        COMMAND ${CMAKE_COMMAND} -E copy_directory
                            "${CEF_ROOT}/Resources/locales"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/locales"
                        COMMENT "Copiando runtime CEF junto al editor")
                else()
                    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Release/libcef.dll"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/libcef.dll"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Resources/chrome_100_percent.pak"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/chrome_100_percent.pak"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Resources/chrome_200_percent.pak"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/chrome_200_percent.pak"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Resources/resources.pak"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resources.pak"
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${CEF_ROOT}/Resources/icudtl.dat"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/icudtl.dat"
                        COMMAND ${CMAKE_COMMAND} -E copy_directory
                            "${CEF_ROOT}/Resources/locales"
                            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/locales"
                        COMMENT "Copiando runtime CEF junto al editor")
                endif()
            endif()
        else()
            message(WARNING "No se encontro CEF en ${CEF_ROOT}; backend CEF no se habilitara.")
        endif()
    endif()

    # Soporte opcional de scripts Java (JNI). Se detecta el JDK con FindJNI y
    # se embeben las rutas de javac/libjvm para el runtime (se pueden
    # sobreescribir con las variables de entorno JAVA_HOME/JAVAC/FUNSHI_LIBJVM).
    # Sin JDK en el sistema el backend simplemente no se compila, y la GUI lo
    # reporta como "sin soporte".
    find_package(JNI QUIET)
    if(FUNSHI_JAVA AND JNI_FOUND)
        find_package(Java QUIET COMPONENTS Development)
        target_sources(funshi_engine PRIVATE
            ${SRC_DIR}/Behaviour/Backends/BackendJava.cpp
            ${SRC_DIR}/Behaviour/Backends/BackendKotlin.cpp)
        target_include_directories(funshi_engine PRIVATE ${JNI_INCLUDE_DIRS})
        target_compile_definitions(funshi_engine PUBLIC FUNSHI_JAVA)
        if(Java_JAVAC_EXECUTABLE)
            target_compile_definitions(funshi_engine
                PRIVATE FUNSHI_JAVAC_DEFAULT="${Java_JAVAC_EXECUTABLE}")
        endif()
        if(JAVA_JVM_LIBRARY)
            target_compile_definitions(funshi_engine
                PRIVATE FUNSHI_LIBJVM_DEFAULT="${JAVA_JVM_LIBRARY}")
        endif()
        if(UNIX)
            target_link_libraries(funshi_engine PRIVATE ${CMAKE_DL_LIBS})
        endif()
        message(STATUS
            "Scripts Java HABILITADOS (javac: ${Java_JAVAC_EXECUTABLE}).")
    elseif(FUNSHI_JAVA)
        message(STATUS
            "FUNSHI_JAVA=ON pero no se encontro el JDK (jni.h): el backend "
            "Java queda desactivado.")
    endif()

    # Cabeceras que un script C++ necesita al compilarse en caliente. El valor
    # horneado es un NOMBRE relativo, no la ruta del workspace de build: el
    # BackendCpp lo resuelve contra la carpeta del ejecutable, asi el mismo
    # binario funciona en el arbol de desarrollo (build/include) y en la
    # instalacion (<app>/include). La ruta absoluta al checkout solo sirve en la
    # maquina que construyo el motor y no existe para el usuario.
    set(FUNSHI_SRC_DIR_RELATIVO "include")
    add_custom_target(funshi_cabeceras_script ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory
                "${CMAKE_BINARY_DIR}/include/Behaviour/Reflection"
                "${CMAKE_BINARY_DIR}/include/Matematicas"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SRC_DIR}/Behaviour/IScriptBehaviour.h"
                "${SRC_DIR}/Behaviour/ScriptGameObject.h"
                "${SRC_DIR}/Behaviour/RedScript.h"
                "${SRC_DIR}/Behaviour/EscenaScript.h"
                "${CMAKE_BINARY_DIR}/include/Behaviour"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SRC_DIR}/Behaviour/Reflection/BehaviourReflection.h"
                "${CMAKE_BINARY_DIR}/include/Behaviour/Reflection"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SRC_DIR}/Matematicas/StructVec3.h"
                "${CMAKE_BINARY_DIR}/include/Matematicas"
        COMMENT "Copiando las cabeceras que necesitan los scripts C++")
    add_dependencies(funshi_engine funshi_cabeceras_script)

    # Compilador C++ a invocar por el BackendCpp. El runtime de C++ del build lo
    # usa la linea de compilacion de los scripts (ComandoCompilacionCpp.h) para
    # no desajustar el CRT.
    target_compile_definitions(funshi_engine
        PUBLIC FUNSHI_SRC_DIR="${FUNSHI_SRC_DIR_RELATIVO}"
               FUNSHI_CXX_COMPILER="${CMAKE_CXX_COMPILER}"
               FUNSHI_CXX_RUNTIME_FLAG="${FUNSHI_CXX_RUNTIME_FLAG}")
    # Raiz de los fuentes del engine, horneada: el exportador de juegos la usa
    # para el add_subdirectory del proyecto de exportacion sin deducirla de
    # rutas relativas al proyecto (que apuntan a FunshiEngine-DATA/, no al engine).
    target_compile_definitions(funshi_engine
        PUBLIC FUNSHI_ENGINE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_include_directories(funshi_engine PUBLIC "${FUNSHI_GENERADO_DIR}")

# 1. Configuracion de GLFW / Android NDK
if(ANDROID)
    target_compile_definitions(funshi_engine PUBLIC
        FUNSHI_GLES3
        IMGUI_IMPL_OPENGL_ES3)
    target_link_libraries(funshi_engine PRIVATE
        log android EGL GLESv3 OpenSLES)
else()
    find_package(glfw3 REQUIRED)
    target_link_libraries(funshi_engine PRIVATE glfw)
endif()

# El punto de entrada del juego exportado (src/Runtime/main_juego.cpp) no forma
# parte de la libreria del motor: lo compila el exportador, al generar el
# proyecto del juego. Sin nadie que lo compile, sus errores aparecen tarde,
# cuando el usuario exporta, y solo en la plataforma que exporta. Este target
# lo compila (sin enlazarlo) en cada build del engine, para que la suite los
# vea antes de exportar.
if(NOT BUILD_RUNTIME AND NOT ANDROID)
    add_library(runtime-compile-check OBJECT ${SRC_DIR}/Runtime/main_juego.cpp)
    target_link_libraries(runtime-compile-check PRIVATE funshi_engine glfw)
endif()

# 2. Configuracion de OpenGL (escritorio; Android enlaza GLESv3/EGL arriba).
if(NOT ANDROID)
    find_package(OpenGL REQUIRED)
    if(TARGET OpenGL::OpenGL)
        target_link_libraries(funshi_engine PRIVATE OpenGL::OpenGL)
    else()
        target_link_libraries(funshi_engine PRIVATE ${OPENGL_LIBRARIES})
    endif()
endif()

# Bullet Physics
if(ANDROID)
    include(FetchContent)
    set(BUILD_BULLET2_DEMOS OFF CACHE BOOL "" FORCE)
    set(BUILD_CPU_DEMOS OFF CACHE BOOL "" FORCE)
    set(BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
    set(BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
    set(BUILD_OPENGL3_DEMOS OFF CACHE BOOL "" FORCE)
    set(BUILD_PYBULLET OFF CACHE BOOL "" FORCE)
    set(BUILD_CLSOCKET OFF CACHE BOOL "" FORCE)
    set(BUILD_ENET OFF CACHE BOOL "" FORCE)
    set(INSTALL_LIBS OFF CACHE BOOL "" FORCE)
    set(USE_GRAPHICAL_BENCHMARK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(funshi_bullet3
        GIT_REPOSITORY https://github.com/bulletphysics/bullet3.git
        GIT_TAG 3.25
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(funshi_bullet3)
    target_include_directories(funshi_engine PUBLIC "${funshi_bullet3_SOURCE_DIR}/src")
    target_link_libraries(funshi_engine PRIVATE
        BulletDynamics BulletCollision LinearMath)
else()
    find_package(Bullet REQUIRED)

    # Si Bullet define targets modernos
    if(TARGET Bullet::BulletDynamics)
        target_link_libraries(funshi_engine PRIVATE
            Bullet::BulletDynamics
            Bullet::BulletCollision
            Bullet::LinearMath
        )
    else()
        # Método clásico: uso de variables
        target_include_directories(funshi_engine PUBLIC ${BULLET_INCLUDE_DIRS})
        target_link_libraries(funshi_engine PRIVATE
            ${BULLET_LIBRARIES}
        )
    endif()
endif()

# meshoptimizer: simplificacion de mallas para los niveles de detalle
# automaticos (Rendering/Mallas/NivelesDetalle). Biblioteca CMake chica, igual
# en todas las plataformas.
include(FetchContent)
FetchContent_Declare(funshi_meshoptimizer
    GIT_REPOSITORY https://github.com/zeux/meshoptimizer.git
    GIT_TAG v0.22
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(funshi_meshoptimizer)
target_link_libraries(funshi_engine PRIVATE meshoptimizer)

# xatlas: segundo juego de UV sin solapes para la luz horneada
# (Rendering/LuzHorneada/UvLightmap). No trae CMake: se baja el codigo (commit
# fijo, MIT) y se compila su unico .cpp como biblioteca propia.
FetchContent_Declare(funshi_xatlas
    URL https://github.com/jpcy/xatlas/archive/f700c7790aaa030e794b52ba7791a05c085faf0c.tar.gz
    URL_HASH SHA256=57b56dbedab3bf0a487e4c0ed3cc3fe79210d4a008d59a8326af59196a3487eb
    SOURCE_SUBDIR sin-cmake)
FetchContent_MakeAvailable(funshi_xatlas)
add_library(funshi_xatlas STATIC ${funshi_xatlas_SOURCE_DIR}/source/xatlas/xatlas.cpp)
target_include_directories(funshi_xatlas PUBLIC ${funshi_xatlas_SOURCE_DIR}/source/xatlas)
set_target_properties(funshi_xatlas PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(funshi_xatlas PRIVATE /w)
else()
    target_compile_options(funshi_xatlas PRIVATE -w)
endif()
find_package(Threads REQUIRED)
target_link_libraries(funshi_xatlas PRIVATE Threads::Threads)
target_link_libraries(funshi_engine PRIVATE funshi_xatlas)

# --- Sanitizers --------------------------------------------------------------
option(ENABLE_ASAN "Enable AddressSanitizer for Debug builds" ON)

# Asegurate de generar en Debug para mejores trazas:
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

# Los flags viven en un target INTERFACE para no duplicarlos: se aplican a la
# libreria y, por propagacion de usage requirements, tambien al ejecutable que
# la enlaza (los link options deben llegar al binario final, no al .a).
add_library(funshi_sanitizers INTERFACE)
if(ENABLE_ASAN AND (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang"))
  message(STATUS "Building with AddressSanitizer (ASan)")
  # Compilación: ASan + mejores stack traces + símbolos + optimización ligera
  target_compile_options(funshi_sanitizers INTERFACE
    -fsanitize=address
    -fno-omit-frame-pointer
    -O1
    -g
  )
  # Enlace: ASan (importante agregar también al linkeo)
  target_link_options(funshi_sanitizers INTERFACE
    -fsanitize=address
  )

  # Opcional pero útil: UndefinedBehaviorSanitizer (UBSan)
  # (si molesta en 3rd-party libs, desactivalo)
  target_compile_options(funshi_sanitizers INTERFACE -fsanitize=undefined)
  target_link_options(funshi_sanitizers INTERFACE -fsanitize=undefined)
endif()
target_link_libraries(funshi_engine PUBLIC funshi_sanitizers)
# ---------------------------------------------------------------------------


# Configuración para Windows
if(WIN32)
    # dbghelp: CapturaBackTrace/SymFromAddr/SymInitialize (RuntimeException).
    # En MinGW los #pragma comment(lib) de MSVC se ignoran, hay que enlazarla.
    target_link_libraries(funshi_engine PRIVATE opengl32 dbghelp ws2_32)
    # Evitar conflicto std::byte (C++17) vs typedef byte en headers Windows (rpcndr.h, etc.)
    target_compile_definitions(funshi_engine PRIVATE _HAS_STD_BYTE=0)
endif()

# Dependencias específicas de Linux de escritorio
if(UNIX AND NOT APPLE AND NOT ANDROID)
    target_link_libraries(funshi_engine PRIVATE
        dl
        X11
        pthread
        util
        Xrandr
        Xi
    )

    # Ncurses
    find_package(Curses REQUIRED)
    target_include_directories(funshi_engine PUBLIC ${CURSES_INCLUDE_DIRS})
    target_link_libraries(funshi_engine PRIVATE ${CURSES_LIBRARIES})
endif()

# ImGui
file(GLOB IMGUI_SRC ${SRC_DIR}/ImGui/*.cpp ${SRC_DIR}/ImGui/backends/*.cpp)
if(ANDROID)
    list(REMOVE_ITEM IMGUI_SRC
        ${SRC_DIR}/ImGui/imgui_impl_glfw.cpp
        ${SRC_DIR}/ImGui/backends/imgui_impl_glfw.cpp)
endif()
target_sources(funshi_engine PRIVATE ${IMGUI_SRC})
target_include_directories(funshi_engine PUBLIC ${SRC_DIR}/ImGui ${SRC_DIR}/ImGui/backends)

# ImGuizmo (fuera de src)
file(GLOB IMGUZIMO_SRC ${CMAKE_CURRENT_SOURCE_DIR}/ImGuizmo/*.cpp)
target_sources(funshi_engine PRIVATE ${IMGUZIMO_SRC})
target_include_directories(funshi_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ImGuizmo)

# nlohmann/json (vendoriado en External/nlohmann) para la configuracion del
# editor (EditorConfig). Mismamente el nombre .hpp cuelga de External/.
target_include_directories(funshi_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/External)

# Assimp (desactivado en Android NDK salvo toolchain externo)
option(USE_ASSIMP "Enable Assimp model loading" ON)
if(USE_ASSIMP AND NOT ANDROID)
    find_package(assimp REQUIRED)
    target_compile_definitions(funshi_engine PRIVATE FUNSHI_USE_ASSIMP)
    target_include_directories(funshi_engine PUBLIC ${ASSIMP_INCLUDE_DIRS})
    target_link_libraries(funshi_engine PRIVATE assimp::assimp)
endif()

# GLM (solo headers): se usa el directorio embebido si existe en el repo; en
# Android se descarga header-only via FetchContent; en escritorio se usa la
# copia del sistema.
set(GLM_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/External/glm")
add_library(funshi_glm INTERFACE)
if(EXISTS "${GLM_INCLUDE_DIR}/glm/glm.hpp")
    target_include_directories(funshi_glm INTERFACE ${GLM_INCLUDE_DIR})
elseif(ANDROID)
    include(FetchContent)
    set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(funshi_glm_src
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 1.0.1
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(funshi_glm_src)
    target_include_directories(funshi_glm INTERFACE "${funshi_glm_src_SOURCE_DIR}")
else()
    find_package(glm REQUIRED)
    target_link_libraries(funshi_glm INTERFACE glm::glm)
endif()
target_link_libraries(funshi_engine PUBLIC funshi_glm)


if(NOT BUILD_RUNTIME)
# Comandos (sistema undo/redo): se enlaza con funshi_engine que provee todas las
# dependencias del motor (ImGui, componentes, EditorController, SceneRegistry).
# Solo se compila el archivo de test; las fuentes del motor vienen del engine.
add_executable(comandos-tests
    ${FUNSHI_TESTS_CI_DIR}/ComandosTests.cpp ${FUNSHI_TESTS_CI_DIR}/ComandosTests2.cpp
)
target_include_directories(comandos-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(comandos-tests PRIVATE funshi_engine)
set_target_properties(comandos-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME comandos-tests COMMAND comandos-tests)

if(WIN32)
    target_link_libraries(comandos-tests PRIVATE dbghelp)
    target_compile_definitions(comandos-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# --- Pruebas headless de serializacion de escena (round-trip y nombres, H-6) --
# Cubre lo que model-serialization-tests no alcanza: guardar -> recargar ->
# conservar nombre, id y jerarquia, y que los objetos nuevos nazcan con nombre.
# Necesita funshi_engine (SceneRegistry/SceneSerializer/EditorController), asi
# que al igual que comandos-tests solo se compila con BUILD_ENGINE=ON.
# Banco de pruebas de fisica: mide, no verifica. Fuera de "all" y sin
# add_test: lo compila solo quien lo pide (ni la CI ni ctest lo corren).
add_executable(banco-fisica EXCLUDE_FROM_ALL ${FUNSHI_TESTS_CI_DIR}/BancoFisica.cpp)
target_link_libraries(banco-fisica PRIVATE funshi_engine)
set_target_properties(banco-fisica PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
# Banco headless de escena: mide consultas por objeto, pasadas por cuadro y
# guardado/carga sobre escenas sinteticas. Igual que banco-fisica: fuera de
# "all" y sin add_test (la CI solo lo compila).
add_executable(banco-escena EXCLUDE_FROM_ALL ${FUNSHI_TESTS_CI_DIR}/BancoEscena.cpp)
target_link_libraries(banco-escena PRIVATE funshi_engine)
set_target_properties(banco-escena PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
if(WIN32)
    target_link_libraries(banco-escena PRIVATE dbghelp)
    target_compile_definitions(banco-escena PRIVATE _HAS_STD_BYTE=0)
endif()

add_executable(escena-serializacion-tests
    ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests2.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests3.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests4.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests5.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests6.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests7.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests8.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests9.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests10.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests11.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests12.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests13.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests14.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests17.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests16.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests15.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests20.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests18.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests22.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests25.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests24.cpp ${FUNSHI_TESTS_CI_DIR}/SceneSerializationTests26.cpp
)
target_include_directories(escena-serializacion-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(escena-serializacion-tests PRIVATE funshi_engine)
set_target_properties(escena-serializacion-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME escena-serializacion-tests COMMAND escena-serializacion-tests)
# Cubre tambien el recorrido de paneles del inspector en un frame headless: si
# ese recorrido no avanza (cuelgue al seleccionar un objeto), la prueba no
# vuelve y CTest la da por fallida por timeout en lugar de quedarse esperando.
set_tests_properties(escena-serializacion-tests PROPERTIES TIMEOUT 60)

# --- Pruebas headless de los invariantes de la escena ------------------------
# Fijan lo que una optimizacion no puede cambiar: punteros estables a objetos y
# componentes, orden de actualizacion por objeto, direccion del transform
# global entre cuadros, bytes de FOB2 tras guardar y recargar y el refresco del
# Color desde auxColor. Necesita funshi_engine, como escena-serializacion-tests.
add_executable(invariantes-escena-tests
    ${FUNSHI_TESTS_CI_DIR}/InvariantesEscenaTests.cpp ${FUNSHI_TESTS_CI_DIR}/InvariantesEscenaTests2.cpp
)
target_include_directories(invariantes-escena-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(invariantes-escena-tests PRIVATE funshi_engine)
set_target_properties(invariantes-escena-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME invariantes-escena-tests COMMAND invariantes-escena-tests)

add_executable(escena-recarga-externa-tests
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/escena_recarga_externa_tests.cpp
)
target_include_directories(escena-recarga-externa-tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(escena-recarga-externa-tests PRIVATE funshi_engine)
set_target_properties(escena-recarga-externa-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME escena-recarga-externa-tests COMMAND escena-recarga-externa-tests)
set_tests_properties(escena-recarga-externa-tests PROPERTIES TIMEOUT 30)

add_executable(red-tests
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/red_tests.cpp
)
target_include_directories(red-tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(red-tests PRIVATE funshi_engine)
set_target_properties(red-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME red-tests COMMAND red-tests)
set_tests_properties(red-tests PROPERTIES TIMEOUT 30)

# --- Pruebas headless de la API de inspeccion de escena ----------------------
# Cubren el contrato de src/Inspeccion: conversiones texto <-> valor, catalogo
# de propiedades de los componentes, filtros de objetos, vistas, mutaciones
# (crear objeto, etiquetar, agregar y quitar componentes, asignar variables) y
# que todo se pueda deshacer.
# Necesita funshi_engine (SceneRegistry/SceneSerializer/EditorController y los
# componentes), asi que solo se compila con BUILD_ENGINE=ON.
add_executable(inspeccion-escena-tests
    ${FUNSHI_TESTS_CI_DIR}/InspeccionEscenaTests.cpp ${FUNSHI_TESTS_CI_DIR}/InspeccionEscenaTests2.cpp
)
target_include_directories(inspeccion-escena-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(inspeccion-escena-tests PRIVATE funshi_engine)
set_target_properties(inspeccion-escena-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME inspeccion-escena-tests COMMAND inspeccion-escena-tests)
set_tests_properties(inspeccion-escena-tests PROPERTIES TIMEOUT 60)

if(WIN32)
    target_link_libraries(inspeccion-escena-tests PRIVATE dbghelp)
    target_compile_definitions(inspeccion-escena-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# --- Pruebas headless del componente emisor de particulas ---------------------
# La simulacion en si es CPU pura (particulas-tests, sin motor), pero el
# componente resuelve la ruta del perfil con la configuracion del editor, asi
# que su suite necesita funshi_engine.
add_executable(emisor-particulas-tests
    ${FUNSHI_TESTS_CI_DIR}/EmisorParticulasTests.cpp
)
target_include_directories(emisor-particulas-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(emisor-particulas-tests PRIVATE funshi_engine)
set_target_properties(emisor-particulas-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME emisor-particulas-tests COMMAND emisor-particulas-tests)

# --- Pruebas headless de ClipAnimacion y AnimadorTransform --------------------
add_executable(animador-transform-tests
    ${FUNSHI_TESTS_CI_DIR}/AnimadorTransformTests.cpp
)
target_include_directories(animador-transform-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(animador-transform-tests PRIVATE funshi_engine)
set_target_properties(animador-transform-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME animador-transform-tests COMMAND animador-transform-tests)

# --- Pruebas headless de animacion esqueletica (skinning GPU + Evaluador) -----
add_executable(animador-esqueletico-tests
    ${FUNSHI_TESTS_CI_DIR}/AnimadorEsqueleticoTests.cpp
)
target_include_directories(animador-esqueletico-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(animador-esqueletico-tests PRIVATE funshi_engine)
set_target_properties(animador-esqueletico-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME animador-esqueletico-tests COMMAND animador-esqueletico-tests)

# --- Pruebas headless de diagramas de animacion, editor de sprites y arbol ----
add_executable(animacion-estados-y-sprites-tests
    ${FUNSHI_TESTS_CI_DIR}/AnimacionEstadosYSpritesTests.cpp
)
target_include_directories(animacion-estados-y-sprites-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(animacion-estados-y-sprites-tests PRIVATE funshi_engine)
set_target_properties(animacion-estados-y-sprites-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME animacion-estados-y-sprites-tests COMMAND animacion-estados-y-sprites-tests)

# --- Prueba headless del campo texturaParticula del emisor -------------------
add_executable(particulas-textura-tests
    ${SRC_DIR}/Objetos/Componentes/Efectos/EmisorParticulas.cpp
    ${SRC_DIR}/Particulas/SistemaParticulas.cpp
    ${SRC_DIR}/Particulas/Perfil/LectorPerfil.cpp
    ${SRC_DIR}/Particulas/Perfil/PerfilParticula.cpp
    ${FUNSHI_TESTS_CI_DIR}/ParticulasTexturaTests.cpp
    ${FUNSHI_TESTS_CI_DIR}/EditorConfigStubs.cpp
)
target_include_directories(particulas-textura-tests PRIVATE ${SRC_DIR} ${CMAKE_SOURCE_DIR}/External)
set_target_properties(particulas-textura-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME particulas-textura-tests COMMAND particulas-textura-tests)

# Perfiles de efecto de particulas: escritor JSON + flujo hasta el emisor. El
# escritor valida las mismas invariantes que la carga, y el emisor lee el
# perfil por ruta (el mismo camino que recorre el drag & drop del inspector).
add_executable(particulas-perfil-tests
    ${SRC_DIR}/Objetos/Componentes/Efectos/EmisorParticulas.cpp
    ${SRC_DIR}/Particulas/SistemaParticulas.cpp
    ${SRC_DIR}/Particulas/Perfil/LectorPerfil.cpp
    ${SRC_DIR}/Particulas/Perfil/EscritorPerfil.cpp
    ${SRC_DIR}/Particulas/Perfil/PerfilParticula.cpp
    ${FUNSHI_TESTS_CI_DIR}/ParticulasPerfilTests.cpp
    ${FUNSHI_TESTS_CI_DIR}/EditorConfigStubs.cpp
)
target_include_directories(particulas-perfil-tests PRIVATE ${SRC_DIR} ${CMAKE_SOURCE_DIR}/External)
set_target_properties(particulas-perfil-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME particulas-perfil-tests COMMAND particulas-perfil-tests)

# --- Pruebas headless de la lectura de datos serializados ---------------------
# Las longitudes y las etiquetas las controla el archivo: si estan corruptas,
# la lectura se corta con un error limpio en vez de reservar una memoria
# absurda (lo que abortaba el motor). Necesita funshi_engine (los componentes
# Script y AudioSource), como escena-serializacion-tests.
add_executable(serializacion-tests
    ${FUNSHI_TESTS_CI_DIR}/SerializacionTests.cpp
)
target_include_directories(serializacion-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(serializacion-tests PRIVATE funshi_engine)
set_target_properties(serializacion-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME serializacion-tests COMMAND serializacion-tests)

# --- Pruebas headless del catalogo de componentes ---------------------------
# La tabla del catalogo es la fuente unica de que componentes existen, en que
# dimension aplican y que requisitos piden; la consumen ComponentFactory y el
# menu del inspector. Necesita funshi_engine (GameObject), como comandos-tests.
add_executable(catalogo-componentes-tests
    ${FUNSHI_TESTS_CI_DIR}/CatalogoComponentesTests.cpp
)
target_include_directories(catalogo-componentes-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(catalogo-componentes-tests PRIVATE funshi_engine)
set_target_properties(catalogo-componentes-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME catalogo-componentes-tests COMMAND catalogo-componentes-tests)

# --- Pruebas headless de los iconos de componente ---------------------------
# El catalogo declara el icono de cada tipo de componente (el nombre del tipo
# ya es el dato persistido, asi que el icono se deriva de el y no se guarda).
# La suite comprueba que todo componente declare icono, que la imagen exista
# en el disco y que la regla resuelva por tipo, por alias y con el prefijo que
# antepone MSVC.
add_executable(iconos-componentes-tests
    ${FUNSHI_TESTS_CI_DIR}/IconosComponentesTests.cpp
)
target_include_directories(iconos-componentes-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(iconos-componentes-tests PRIVATE funshi_engine)
set_target_properties(iconos-componentes-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME iconos-componentes-tests COMMAND iconos-componentes-tests)

# --- Pruebas headless de las regiones con material propio de una malla -----
# El importador antes concatenaba las sub-mallas y perdia el material de cada
# una; ahora la malla guarda una region (rango de indices + nombre del
# material) por sub-malla. La suite carga un .obj con dos materiales reales.
add_executable(malla-regiones-tests
    ${FUNSHI_TESTS_CI_DIR}/MallaRegionesTests.cpp
)
target_include_directories(malla-regiones-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(malla-regiones-tests PRIVATE funshi_engine)
set_target_properties(malla-regiones-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME malla-regiones-tests COMMAND malla-regiones-tests)

if(FUNSHI_TESTS_LOCALES)
# --- Pruebas headless del dibujado de mallas por regiones --------------------
# Con un backend falso (sin GPU) se comprueba que MeshRenderer invoca
# drawMesh(handle, firstIndex, indexCount) una vez por region, con el rango
# de indices exacto de cada una, y que una malla sin regiones se dibuja entera.
add_executable(render-regiones-tests
    ${FUNSHI_TESTS_LOCAL_DIR}/RenderRegionesTests.cpp
)
target_include_directories(render-regiones-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(render-regiones-tests PRIVATE funshi_engine)
set_target_properties(render-regiones-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME render-regiones-tests COMMAND render-regiones-tests)
endif()


if(FUNSHI_TESTS_LOCALES)
# --- Pruebas headless del camino completo del componente Model (drag&drop) ---
# AssetManager -> resolverDibujoModelo -> intentarRenderMesh -> regiones.
add_executable(modelo-component-render-tests
    ${FUNSHI_TESTS_LOCAL_DIR}/ModeloModelComponentTests.cpp
)
target_include_directories(modelo-component-render-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(modelo-component-render-tests PRIVATE funshi_engine)
set_target_properties(modelo-component-render-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME modelo-component-render-tests COMMAND modelo-component-render-tests)
endif()

# --- Pruebas headless de los materiales por region ---------------------------
# El componente Materiales guarda una region por parte de la malla con su
# material, y el resolvedor decide que material se dibuja en cada region.
add_executable(materiales-regiones-tests
    ${FUNSHI_TESTS_CI_DIR}/MaterialesRegionesTests.cpp
)
target_include_directories(materiales-regiones-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(materiales-regiones-tests PRIVATE funshi_engine)
set_target_properties(materiales-regiones-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME materiales-regiones-tests COMMAND materiales-regiones-tests)

# --- Pruebas headless de las primitivas 3D en CPU ----------------------------
# La esfera es la muestra de un material (el editor la dibuja en una textura
# para mostrar como queda). Es geometria pura, sin OpenGL.
add_executable(primitivas3d-tests
    ${FUNSHI_TESTS_CI_DIR}/Primitivas3DTests.cpp
)
target_include_directories(primitivas3d-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(primitivas3d-tests PRIVATE funshi_engine)
set_target_properties(primitivas3d-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME primitivas3d-tests COMMAND primitivas3d-tests)

# --- Pruebas headless de la vista previa de material ------------------------
# La esfera de muestra del panel del material: un servicio con su render
# target y su renderer propio. La suite comprueba su contrato con un backend
# falso (sin GPU): vistas por clave, render target, viewport y el material
# editado llegando al shader.
add_executable(preview-material-tests
    ${FUNSHI_TESTS_CI_DIR}/PreviewMaterialTests.cpp
)
target_include_directories(preview-material-tests PRIVATE
    ${SRC_DIR}
    ${SRC_DIR}/ImGui
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(preview-material-tests PRIVATE funshi_engine)
set_target_properties(preview-material-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME preview-material-tests COMMAND preview-material-tests)

# --- Pruebas headless de impostores 3D (horneado sin Blender) ---------------
# Comprueba la matematica de encuadre/atlas/billboard y el horneado en dos
# RenderTargets (albedo transparente + mapa de normales) sobre backend falso.
add_executable(impostor-tests
    ${FUNSHI_TESTS_CI_DIR}/ImpostorTests.cpp
)
target_include_directories(impostor-tests PRIVATE
    ${SRC_DIR}
    ${SRC_DIR}/ImGui
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(impostor-tests PRIVATE funshi_engine)
set_target_properties(impostor-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME impostor-tests COMMAND impostor-tests)

# --- Pruebas headless de integracion renderer/runtime v0.0.45 ---------------
# Comprueba cache estatico/dinamico de sombras, shaders custom por material,
# transparencia/depthMask, mallas dinamicas, ApiScriptGameObject v19 y las
# llamadas de estado de GL por pasada.
add_executable(render-v45-tests
    ${FUNSHI_TESTS_CI_DIR}/RenderV45Tests.cpp ${FUNSHI_TESTS_CI_DIR}/RenderV45Tests2.cpp ${FUNSHI_TESTS_CI_DIR}/RenderV45Tests3.cpp
    ${FUNSHI_TESTS_CI_DIR}/RenderV45Tests4.cpp ${FUNSHI_TESTS_CI_DIR}/RenderV45Tests5.cpp
)
target_include_directories(render-v45-tests PRIVATE
    ${SRC_DIR}
    ${SRC_DIR}/ImGui
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(render-v45-tests PRIVATE funshi_engine)
set_target_properties(render-v45-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME render-v45-tests COMMAND render-v45-tests)

# --- Pruebas headless de la exportacion de juegos ---------------------------
# El dialogo de exportacion y el estado que lleva (fase, resultado, mensaje)
# son reglas de dominio: se comprueban sin ventana, con la barra de menu
# reflejando el proyecto activo en el dialogo.
add_executable(exportacion-tests
    ${FUNSHI_TESTS_CI_DIR}/ExportacionTests.cpp
)
target_include_directories(exportacion-tests PRIVATE
    ${SRC_DIR}
    ${SRC_DIR}/ImGui
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(exportacion-tests PRIVATE funshi_engine)
set_target_properties(exportacion-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME exportacion-tests COMMAND exportacion-tests)

if(WIN32)
    target_link_libraries(escena-serializacion-tests PRIVATE dbghelp)
    target_compile_definitions(escena-serializacion-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(invariantes-escena-tests PRIVATE dbghelp)
    target_compile_definitions(invariantes-escena-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(catalogo-componentes-tests PRIVATE dbghelp)
    target_compile_definitions(catalogo-componentes-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(iconos-componentes-tests PRIVATE dbghelp)
    target_compile_definitions(iconos-componentes-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(malla-regiones-tests PRIVATE dbghelp)
    target_compile_definitions(malla-regiones-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(materiales-regiones-tests PRIVATE dbghelp)
    target_compile_definitions(materiales-regiones-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(primitivas3d-tests PRIVATE dbghelp)
    target_compile_definitions(primitivas3d-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(preview-material-tests PRIVATE dbghelp)
    target_compile_definitions(preview-material-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(exportacion-tests PRIVATE dbghelp)
    target_compile_definitions(exportacion-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(serializacion-tests PRIVATE dbghelp)
    target_compile_definitions(serializacion-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# --- Pruebas headless de las interfaces de juego (HUD) ---
# InterfacesJuego::recolectarDeEscena es logica pura sobre la lista de objetos
# de la escena: verifica que se recolecten TODAS las interfaces referenciadas
# (no solo la primera) y en orden. Necesita funshi_engine (GameObject), como
# catalogo-componentes-tests.
add_executable(interfaces-juego-tests
    ${FUNSHI_TESTS_CI_DIR}/InterfacesJuegoTests.cpp
)
target_include_directories(interfaces-juego-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(interfaces-juego-tests PRIVATE funshi_engine)
set_target_properties(interfaces-juego-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME interfaces-juego-tests COMMAND interfaces-juego-tests)

if(WIN32)
    target_link_libraries(interfaces-juego-tests PRIVATE dbghelp)
    target_compile_definitions(interfaces-juego-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# Canvas: que objetos se dibujan, en que orden y con que rectangulo, y que
# widget recibe el raton. Necesita funshi_engine (GameObject).
add_executable(canvas-tests
    ${FUNSHI_TESTS_CI_DIR}/CanvasTests.cpp
    ${FUNSHI_TESTS_CI_DIR}/CanvasTests3D.cpp
)
target_include_directories(canvas-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(canvas-tests PRIVATE funshi_engine)
set_target_properties(canvas-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME canvas-tests COMMAND canvas-tests)

# --- Pruebas headless del atlas de la fuente y de la geometria del Canvas en
# modo Camara y Mundo (sin GL: el atlas y los triangulos se arman en CPU).
add_executable(atlas-tests
    ${FUNSHI_TESTS_CI_DIR}/AtlasFuenteTests.cpp
)
target_include_directories(atlas-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_SOURCE_DIR}/External/imgui
)
target_link_libraries(atlas-tests PRIVATE funshi_engine)
target_compile_definitions(atlas-tests PRIVATE
    FUNSHI_FUENTES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Fuentes")
set_target_properties(atlas-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME atlas-tests COMMAND atlas-tests)

if(WIN32)
    target_link_libraries(atlas-tests PRIVATE dbghelp)
    target_compile_definitions(atlas-tests PRIVATE _HAS_STD_BYTE=0)
endif()

if(WIN32)
    target_link_libraries(canvas-tests PRIVATE dbghelp)
    target_compile_definitions(canvas-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# --- Pruebas headless del tileset (JSON estilo Tiled) y del componente Tilemap
# Cubre el parseo del tileset, la geometria de la grilla, el flag de solidez por
# tile, el pintado por capas, el horneado de la malla, el round-trip binario y
# la shape compuesta del TilemapCollider (tramos horizontales de tiles solidos).
add_executable(tilemap-tests
    ${FUNSHI_TESTS_CI_DIR}/TilemapTests.cpp
    ${FUNSHI_TESTS_CI_DIR}/TilemapTests2.cpp
    ${FUNSHI_TESTS_CI_DIR}/TilemapTests3.cpp
)
target_include_directories(tilemap-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(tilemap-tests PRIVATE funshi_engine)
set_target_properties(tilemap-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME tilemap-tests COMMAND tilemap-tests)

if(WIN32)
    target_link_libraries(tilemap-tests PRIVATE dbghelp)
    target_compile_definitions(tilemap-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# --- Pruebas del terreno ------------------------------------------------------
# Grilla y quadtree CDLOD, componente Terreno (.ftern, consultas, escena) y la
# forma de colision por bloques en un mundo de Bullet. Sin contexto grafico.
add_executable(terreno-tests
    ${FUNSHI_TESTS_CI_DIR}/TerrenoTests.cpp
    ${FUNSHI_TESTS_CI_DIR}/TerrenoTestsPinceles.cpp
    ${FUNSHI_TESTS_CI_DIR}/TerrenoTestsCapas.cpp
    ${FUNSHI_TESTS_CI_DIR}/TerrenoTestsResolucion.cpp
)
target_include_directories(terreno-tests PRIVATE
    ${SRC_DIR}
    ${FUNSHI_TESTS_CI_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(terreno-tests PRIVATE funshi_engine)
# La prueba arma su propio mundo de Bullet: el motor enlaza Bullet en privado,
# asi que los headers y las bibliotecas se piden aca tambien.
if(TARGET Bullet::BulletDynamics)
    target_link_libraries(terreno-tests PRIVATE
        Bullet::BulletDynamics Bullet::BulletCollision Bullet::LinearMath)
else()
    target_include_directories(terreno-tests PRIVATE ${BULLET_INCLUDE_DIRS})
    target_link_libraries(terreno-tests PRIVATE ${BULLET_LIBRARIES})
endif()
set_target_properties(terreno-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME terreno-tests COMMAND terreno-tests)

if(WIN32)
    target_link_libraries(terreno-tests PRIVATE dbghelp)
    target_compile_definitions(terreno-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# --- Pruebas headless del motor de Input Actions para juegos ------------------
add_executable(input-actions-tests
    ${FUNSHI_TESTS_CI_DIR}/InputActionsTests.cpp
)
target_include_directories(input-actions-tests PRIVATE
    ${SRC_DIR}
    ${FUNSHI_TESTS_CI_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(input-actions-tests PRIVATE funshi_engine)
set_target_properties(input-actions-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME input-actions-tests COMMAND input-actions-tests)
if(WIN32)
    target_link_libraries(input-actions-tests PRIVATE dbghelp)
    target_compile_definitions(input-actions-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# --- Pruebas del componente unificado InterfazGrafica (Nativa + Web + Kotlin UI) ---
add_executable(interfaz-grafica-tests
    ${FUNSHI_TESTS_CI_DIR}/InterfazGraficaTests.cpp
)
target_include_directories(interfaz-grafica-tests PRIVATE
    ${SRC_DIR}
    ${FUNSHI_TESTS_CI_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(interfaz-grafica-tests PRIVATE funshi_engine)
set_target_properties(interfaz-grafica-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(WIN32)
    target_link_libraries(interfaz-grafica-tests PRIVATE dbghelp)
    target_compile_definitions(interfaz-grafica-tests PRIVATE _HAS_STD_BYTE=0)
endif()
add_test(NAME interfaz-grafica-tests COMMAND interfaz-grafica-tests)
set_tests_properties(interfaz-grafica-tests PROPERTIES COST 30)
funshi_temp_propio(interfaz-grafica-tests)

# --- Pruebas headless de soporte Android (GLES 3.0, WebView y Gradle/NDK) ---
add_executable(android-support-tests
    ${FUNSHI_TESTS_CI_DIR}/AndroidSupportTests.cpp
)
target_include_directories(android-support-tests PRIVATE
    ${SRC_DIR}
    ${FUNSHI_TESTS_CI_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(android-support-tests PRIVATE funshi_engine)
set_target_properties(android-support-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(WIN32)
    target_link_libraries(android-support-tests PRIVATE dbghelp)
    target_compile_definitions(android-support-tests PRIVATE _HAS_STD_BYTE=0)
endif()
add_test(NAME android-support-tests COMMAND android-support-tests)

# --- Pruebas del gestor de Toolchains y Pruebas y Entorno (Android/scrcpy/adb) ---
add_executable(toolchains-tests
    ${FUNSHI_TESTS_CI_DIR}/ToolchainsTests.cpp
)
target_include_directories(toolchains-tests PRIVATE
    ${SRC_DIR}
    ${FUNSHI_TESTS_CI_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(toolchains-tests PRIVATE funshi_engine)
set_target_properties(toolchains-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(WIN32)
    target_link_libraries(toolchains-tests PRIVATE dbghelp)
    target_compile_definitions(toolchains-tests PRIVATE _HAS_STD_BYTE=0)
endif()
add_test(NAME toolchains-tests COMMAND toolchains-tests)

# --- Pruebas headless del Simulador de Telefono del editor ---
add_executable(simulador-telefono-tests
    ${FUNSHI_TESTS_CI_DIR}/SimuladorTelefonoTests.cpp
)
target_include_directories(simulador-telefono-tests PRIVATE
    ${SRC_DIR}
    ${FUNSHI_TESTS_CI_DIR}
)
set_target_properties(simulador-telefono-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME simulador-telefono-tests COMMAND simulador-telefono-tests)

# --- Pruebas headless del sistema de Prefabs (round-trip y validacion) -------
# Cubre: guardar prefab -> instanciar -> conservar nombre, tag, jerarquia,
# componentes, Transform; PrefabLibrary cache y validacion de archivos corruptos.
add_executable(prefab-tests
    ${FUNSHI_TESTS_CI_DIR}/PrefabTests.cpp ${FUNSHI_TESTS_CI_DIR}/PrefabTests2.cpp
)
target_include_directories(prefab-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(prefab-tests PRIVATE funshi_engine)
set_target_properties(prefab-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME prefab-tests COMMAND prefab-tests)

if(FUNSHI_TESTS_LOCALES)
# Arrastre de archivos a la escena / inspector: clasificacion de archivos por
# tipo, rayo de pantalla y creacion de objetos (con undo) por tipo de archivo.
add_executable(arrastre-archivos-tests
    ${FUNSHI_TESTS_LOCAL_DIR}/ArrastreArchivosTests.cpp
)
target_include_directories(arrastre-archivos-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(arrastre-archivos-tests PRIVATE funshi_engine)
set_target_properties(arrastre-archivos-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME arrastre-archivos-tests COMMAND arrastre-archivos-tests)
endif()

# Nucleo del manifiesto de assets de la escena (SceneAssets.json): headless,
# sin GameObjects (como MenuModel). Cubre JSON round-trip, tolerancia a
# archivos corruptos/inexistentes, relativizacion/absolutizacion contra la
# raiz de assets y la regla de precedencia del manifiesto sobre el .db.
add_executable(manifiesto-assets-tests
    ${SRC_DIR}/Configuracion/ProjectPaths.cpp
    ${SRC_DIR}/Configuracion/ProjectManager.cpp
    ${SRC_DIR}/Configuracion/Proyecto/ArchivoProyecto.cpp
    ${SRC_DIR}/Configuracion/ConfigPersistence.cpp
    ${SRC_DIR}/Scenes/Serializacion/ManifiestoAssetsCore.cpp
    ${SRC_DIR}/Configuracion/EditorConfig.cpp
    ${FUNSHI_TESTS_CI_DIR}/ManifiestoAssetsTests.cpp
)
target_link_libraries(manifiesto-assets-tests PRIVATE funshi_diagnostics_core)
target_include_directories(manifiesto-assets-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
set_target_properties(manifiesto-assets-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME manifiesto-assets-tests COMMAND manifiesto-assets-tests)

# Orquestador de estados de GUI (la "funcion de marco" de F5/F6/F7 y las teclas)
# tambien es pura logica de estados y se prueba headless: cubre las reglas por
# estado de Play/Pausa/Stop, Escape -> menu e "Iniciar Estudio" -> editor.
add_executable(orquestador-estado-tests
    ${SRC_DIR}/States/ApplicationStateMachine.cpp
    ${SRC_DIR}/States/OrquestadorEstadoGUI.cpp
    ${FUNSHI_TESTS_CI_DIR}/OrquestadorEstadoTests.cpp
)
set_target_properties(orquestador-estado-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME orquestador-estado-tests COMMAND orquestador-estado-tests)

# Canal de control del editor (FunshiCLI editor.*): protocolo, reglas de
# Play/Depuracion/Pausa/avance sobre el orquestador, teclas y mouse de los
# scripts, y una ida y vuelta real por UDP local con captura a PNG. Headless:
# la lectura de la ventana se reemplaza por una imagen fija.
add_executable(control-editor-tests
    ${SRC_DIR}/Control/ProtocoloControl.cpp
    ${SRC_DIR}/Control/AccionesControlEditor.cpp
    ${SRC_DIR}/Control/EstadisticasControl.cpp
    ${SRC_DIR}/Rendering/Estadisticas/EstadisticasCuadro.cpp
    ${SRC_DIR}/Control/PuenteControlEditor.cpp
    ${SRC_DIR}/States/ApplicationStateMachine.cpp
    ${SRC_DIR}/States/OrquestadorEstadoGUI.cpp
    ${SRC_DIR}/Input/InputScripts.cpp
    ${SRC_DIR}/Red/SocketUdp.cpp
    ${FUNSHI_TESTS_CI_DIR}/ControlEditorTests.cpp
)
target_include_directories(control-editor-tests PRIVATE ${SRC_DIR} ${CMAKE_SOURCE_DIR}/External)
target_link_libraries(control-editor-tests PRIVATE funshi_miniz)
if(WIN32)
    target_link_libraries(control-editor-tests PRIVATE ws2_32)
endif()
set_target_properties(control-editor-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME control-editor-tests COMMAND control-editor-tests)
set_tests_properties(control-editor-tests PROPERTIES TIMEOUT 60)

# TemaEditor (aplicacion del perfil de apariencia al estilo de ImGui) se prueba
# headless como los anteriores: el estilo solo necesita el contexto de ImGui,
# sin backends ni pila grafica. Cubre la regresion "el color de acento no llega
# a toda la interfaz": verifica que con un acento no azul NINGUN rol de la
# paleta conserve el azul de fabrica de Dear ImGui (FrameBg, Tab, Border,
# TableHeaderBg, TextLink, DragDropTarget...), que con el acento por defecto no
# cambie el aspecto historico, y que el modo B/N siga dejando todo monocromo.
add_executable(tema-tests
    ${SRC_DIR}/ImGui/imgui.cpp
    ${SRC_DIR}/ImGui/imgui_draw.cpp
    ${SRC_DIR}/ImGui/imgui_tables.cpp
    ${SRC_DIR}/ImGui/imgui_widgets.cpp
    ${SRC_DIR}/GUI/Tema/TemaEditor.cpp
    ${SRC_DIR}/GUI/Tema/EscalaInterfaz.cpp
    ${FUNSHI_TESTS_CI_DIR}/TemaEditorTests.cpp
)
target_include_directories(tema-tests PRIVATE ${SRC_DIR} ${SRC_DIR}/ImGui)
set_target_properties(tema-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME tema-tests COMMAND tema-tests)

# Controles compartidos del Inspector (GUI/Widgets): cajas con cabecera, filas
# con la columna de etiquetas al 38% y vectores X/Y/Z en una fila. Se dibujan
# cuadros sin backend y se mira la geometria y el estado que dejan.
add_executable(widgets-tests
    ${SRC_DIR}/ImGui/imgui.cpp
    ${SRC_DIR}/ImGui/imgui_draw.cpp
    ${SRC_DIR}/ImGui/imgui_tables.cpp
    ${SRC_DIR}/ImGui/imgui_widgets.cpp
    ${SRC_DIR}/GUI/Widgets/Widgets.cpp
    ${SRC_DIR}/GUI/Widgets/WidgetsPanel.cpp
    ${SRC_DIR}/GUI/Widgets/WidgetsModales.cpp
    ${FUNSHI_TESTS_CI_DIR}/WidgetsTests.cpp
)
target_include_directories(widgets-tests PRIVATE ${SRC_DIR} ${SRC_DIR}/ImGui)
set_target_properties(widgets-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME widgets-tests COMMAND widgets-tests)

# Idiomas del editor (Textos.inc): todos los textos traducidos, los mismos %
# que el idioma 0 y un glifo en las fuentes de Fuentes/ para cada caracter.
add_executable(idiomas-tests
    ${SRC_DIR}/ImGui/imgui.cpp
    ${SRC_DIR}/ImGui/imgui_draw.cpp
    ${SRC_DIR}/ImGui/imgui_tables.cpp
    ${SRC_DIR}/ImGui/imgui_widgets.cpp
    ${SRC_DIR}/Localizacion/Localizacion.cpp
    ${FUNSHI_TESTS_CI_DIR}/IdiomasTests.cpp
)
target_include_directories(idiomas-tests PRIVATE ${SRC_DIR} ${SRC_DIR}/ImGui)
target_compile_definitions(idiomas-tests PRIVATE
    FUNSHI_FUENTES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Fuentes")
set_target_properties(idiomas-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME idiomas-tests COMMAND idiomas-tests)

# --- Pruebas del InterfaceComponent (serializacion binaria) ------------------
# El componente guarda la ruta del .html de la interfaz mas su colocacion; el
# formato nuevo lleva una marca para distinguirse del payload viejo (solo el
# nombre). La prueba cubre el round-trip y que el lector del formato viejo no
# consuma bytes de mas (lo que desalinearia los componentes siguientes).
# Compila InterfaceComponent.cpp suelto (sin funshi_engine), pero el componente
# usa glm (headers de matematicas), que no esta disponible en un build sin
# dependencias externas: por eso vive en el bloque del motor y no en el de las
# pruebas headless.
add_executable(interface-component-tests
    ${SRC_DIR}/Configuracion/ConfigPersistence.cpp
    ${SRC_DIR}/Configuracion/EditorConfig.cpp
    ${SRC_DIR}/Objetos/Componentes/Interfaz/InterfaceComponent.cpp
    ${FUNSHI_TESTS_CI_DIR}/InterfaceComponentTests.cpp
)
target_link_libraries(interface-component-tests PRIVATE
    funshi_project_core funshi_diagnostics_core funshi_glm)
target_include_directories(interface-component-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
set_target_properties(interface-component-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME interface-component-tests COMMAND interface-component-tests)

# --- Pruebas de la rotacion en grados de Euler del Inspector ----------------
# El Transform guarda angulo + eje; el Inspector muestra Euler. La prueba
# comprueba que la conversion de ida y vuelta conserva la rotacion. Usa glm,
# por eso vive en el bloque del motor.
add_executable(rotacion-euler-tests
    ${SRC_DIR}/GUI/ObjetosGUI/Transform/RotacionEuler.cpp
    ${FUNSHI_TESTS_CI_DIR}/RotacionEulerTests.cpp
)
target_link_libraries(rotacion-euler-tests PRIVATE funshi_glm)
target_include_directories(rotacion-euler-tests PRIVATE ${SRC_DIR})
set_target_properties(rotacion-euler-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME rotacion-euler-tests COMMAND rotacion-euler-tests)

# --- Pruebas del runtime de interfaces web (HUD) ----------------------------
# WebUIRuntime (registro/seleccion/despacho) y VistasWebUI (ciclo de vida de las
# vistas) corren enteros con el backend nulo, sin CEF ni GL. Compilan sueltos
# (sin funshi_engine) y necesitan glm, como las anteriores.
add_executable(webui-runtime-tests
    ${SRC_DIR}/Configuracion/ConfigPersistence.cpp
    ${SRC_DIR}/Configuracion/EditorConfig.cpp
    ${SRC_DIR}/WebUI/WebUIRuntime.cpp
    ${SRC_DIR}/WebUI/VistasWebUI.cpp
    ${SRC_DIR}/WebUI/EstadoInterfaces.cpp
    ${SRC_DIR}/Objetos/Componentes/Interfaz/InterfaceComponent.cpp
    ${FUNSHI_TESTS_CI_DIR}/WebUIRuntimeTests.cpp
)
target_link_libraries(webui-runtime-tests PRIVATE
    funshi_project_core funshi_diagnostics_core funshi_glm)
target_include_directories(webui-runtime-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
set_target_properties(webui-runtime-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME webui-runtime-tests COMMAND webui-runtime-tests)

# --- Pruebas headless del sistema de shaders ----------------------------------
# El preprocesador de #include (resuelto en CPU: OpenGL 3.3 no tiene
# ARB_shading_language_include) y el gestor de shaders (un programa por
# nombre, compilado una vez y compartido). El backend es falso: sin pila
# grafica ni driver.
# Compilan sueltos (sin funshi_engine), pero el contrato del backend de render
# usa glm (headers de matematicas), que no esta disponible en un build sin
# dependencias externas: por eso viven en el bloque del motor y no en el de las
# pruebas headless.
add_executable(shaders-tests
    ${SRC_DIR}/Rendering/Shaders/PreprocesadorShaders.cpp
    ${SRC_DIR}/Rendering/Shaders/GestorShaders.cpp
    ${SRC_DIR}/Rendering/Shaders/ShaderProgram.cpp
    ${SRC_DIR}/Rendering/Efectos/EfectosPantalla.cpp
    ${SRC_DIR}/Rendering/Efectos/ResolucionEfectos.cpp
    ${SRC_DIR}/Rendering/Efectos/ReflexionUniforms.cpp
    ${SRC_DIR}/Rendering/Efectos/PlantillaEfecto.cpp
    ${FUNSHI_TESTS_CI_DIR}/ShadersTests.cpp ${FUNSHI_TESTS_CI_DIR}/ShadersTestsEfectos.cpp
    ${FUNSHI_TESTS_CI_DIR}/ShadersTestsEfectos2.cpp
)
target_link_libraries(shaders-tests PRIVATE
    funshi_diagnostics_core funshi_glm funshi_escena)
target_include_directories(shaders-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
set_target_properties(shaders-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME shaders-tests COMMAND shaders-tests)

# --- Pruebas headless del sistema de sombras ----------------------------------
# La matriz de la luz (CPU puro), el componente de sombras y la seleccion de
# proyectores. La matriz se construye con glm (headers de matematicas), que no
# esta disponible en un build sin dependencias externas: por eso vive en el
# bloque del motor y no en el de las pruebas headless.
add_executable(sombras-tests
    ${SRC_DIR}/Iluminacion/MatrizLuz.cpp
    ${SRC_DIR}/Objetos/Componentes/Sombras/Sombras.cpp
    ${SRC_DIR}/Rendering/Sombras/MapaSombras.cpp
    ${SRC_DIR}/Rendering/Sombras/CacheSombras.cpp
    ${SRC_DIR}/Rendering/Escena/DescarteObjetos.cpp
    ${SRC_DIR}/Rendering/Escena/OrdenDibujo.cpp
    ${SRC_DIR}/Rendering/Escena/PiramideProfundidad.cpp
    ${FUNSHI_TESTS_CI_DIR}/SombrasTests.cpp ${FUNSHI_TESTS_CI_DIR}/SombrasTests2.cpp
    ${FUNSHI_TESTS_CI_DIR}/SombrasTests3.cpp ${FUNSHI_TESTS_CI_DIR}/SombrasTests4.cpp
)
target_link_libraries(sombras-tests PRIVATE
    funshi_diagnostics_core funshi_glm)
target_include_directories(sombras-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
set_target_properties(sombras-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME sombras-tests COMMAND sombras-tests)

# --- Pruebas headless del sistema de luces ------------------------------------
# La recogida de las luces de la escena y el paralelismo entre la lista de
# luces y la de duenos (lo usa el pase de sombras para saber a que luz
# pertenece cada mapa). Necesita funshi_engine (GameObject, Light, Transform),
# como catalogo-componentes-tests.
add_executable(iluminacion-tests
    ${FUNSHI_TESTS_CI_DIR}/IluminacionTests.cpp
)
target_include_directories(iluminacion-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
)
target_link_libraries(iluminacion-tests PRIVATE funshi_engine)
set_target_properties(iluminacion-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME iluminacion-tests COMMAND iluminacion-tests)


if(WIN32)
    target_link_libraries(manifiesto-assets-tests PRIVATE dbghelp)
    target_link_libraries(orquestador-estado-tests PRIVATE dbghelp)
    target_link_libraries(tema-tests PRIVATE dbghelp)
    target_link_libraries(widgets-tests PRIVATE dbghelp)
    target_compile_definitions(manifiesto-assets-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(orquestador-estado-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(tema-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(widgets-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(interface-component-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(webui-runtime-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(iluminacion-tests PRIVATE _HAS_STD_BYTE=0)
endif()

endif() # NOT BUILD_RUNTIME (sin pruebas del bloque editor)

endif()



if(NOT BUILD_RUNTIME)
enable_testing()

# --- Pruebas headless del subsistema FileManager (sin pila gráfica) ---------
# Compilan en cualquier plataforma (solo std C++17 + los headers de ImGui para
# TreeGUI.h) y ejercitan GestorDeArchivos/FileManager/FileSystemWatcher contra
# un proyecto temporal, sin ventanas. Registradas en ctest.

# Plugins de prueba del sistema de mods: bibliotecas compartidas que exportan
# (o no) la funcion de entrada que el motor busca en el binario de un mod. Los
# tests las empaquetan como .fmod y las cargan de verdad, para ejercitar el
# cargador con un binario real y no con un mock. El token (A/B/S) distingue las
# variantes en el archivo de log del test.
function(funshi_mods_test_plugin nombre token)
    add_library(${nombre} SHARED
        ${FUNSHI_TESTS_CI_DIR}/ModsTestPlugin.cpp)
    target_include_directories(${nombre} PRIVATE ${SRC_DIR})
    target_compile_definitions(${nombre} PRIVATE FUNSHI_MODS_TEST_TOKEN_${token})
    set_target_properties(${nombre} PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    if(MINGW)
        # Enlazado estatico: el plugin no arrastra el runtime de C++ ni
        # libgcc, que en la maquina donde se carga pueden no estar.
        target_link_options(${nombre} PRIVATE -static)
    endif()
endfunction()

funshi_mods_test_plugin(mods-test-plugin-a A)
funshi_mods_test_plugin(mods-test-plugin-b B)
funshi_mods_test_plugin(mods-test-plugin-sin-simbolo S)
target_compile_definitions(mods-test-plugin-sin-simbolo
    PRIVATE FUNSHI_MODS_TEST_SIN_SIMBOLO)

# Rutas de los plugins de prueba, resueltas en tiempo de generacion: el test
# las empaqueta en un .fmod y las carga de verdad.
# El header se genera por configuracion porque la ruta del plugin depende de
# ella: con un generador multi-config (Visual Studio, Ninja Multi-Config) cada
# configuracion compila en su propia carpeta, de modo que un unico archivo con
# un unico contenido no valdria para todas. El include del test apunta a la
# carpeta de la configuracion que se esta compilando.
file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>/RutasPluginsMods.h CONTENT
"// Generado por CMake. No editar a mano.
#pragma once
#define FUNSHI_MODS_PLUGIN_A \"$<TARGET_FILE:mods-test-plugin-a>\"
#define FUNSHI_MODS_PLUGIN_B \"$<TARGET_FILE:mods-test-plugin-b>\"
#define FUNSHI_MODS_PLUGIN_SIN_SIMBOLO \"$<TARGET_FILE:mods-test-plugin-sin-simbolo>\"
")

# Nucleo del sistema de mods (.fmod): versiones semver minimas (ModVersion,
# RangoVersion) y el esquema del manifiesto (ManifiestoMod). Headless y sin GUI
# ni GLFW (solo nlohmann/json de External), por eso vive en este bloque de
# targets headless y compila tambien con BUILD_ENGINE=OFF. Cubre parseo,
# cortafuegos de esquemaVersion, validacion de campos, dependencias/conflictos
# y lectura desde disco.
add_executable(mods-tests
    ${SRC_DIR}/Mods/Formato/ModVersion.cpp
    ${SRC_DIR}/Mods/Formato/ManifiestoMod.cpp
    ${SRC_DIR}/Mods/Formato/LectorZip.cpp
    ${SRC_DIR}/Mods/Carga/GestorMods.cpp
    ${SRC_DIR}/Mods/Carga/CargadorMods.cpp
    ${SRC_DIR}/Mods/Api/RegistroPanelesMods.cpp
    ${SRC_DIR}/Mods/Api/ServiciosMods.cpp
    ${SRC_DIR}/Configuracion/ProjectPaths.cpp
    ${SRC_DIR}/Configuracion/ProjectManager.cpp
    ${SRC_DIR}/Configuracion/Proyecto/ArchivoProyecto.cpp
    ${FUNSHI_TESTS_CI_DIR}/ModsTests.cpp ${FUNSHI_TESTS_CI_DIR}/ModsTests2.cpp ${FUNSHI_TESTS_CI_DIR}/ModsTests3.cpp ${FUNSHI_TESTS_CI_DIR}/ModsTests4.cpp
)
target_link_libraries(mods-tests PRIVATE funshi_diagnostics_core funshi_miniz)
target_include_directories(mods-tests PRIVATE
    ${SRC_DIR}
    ${CMAKE_SOURCE_DIR}/External
    ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>
)
set_target_properties(mods-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
# Los plugins se empaquetan como .fmod y se cargan en el test: tienen que
# estar construidos antes de que corra.
add_dependencies(mods-tests
    mods-test-plugin-a mods-test-plugin-b mods-test-plugin-sin-simbolo)
add_test(NAME mods-tests COMMAND mods-tests)

add_executable(diagnostic-registry-tests
    ${FUNSHI_TESTS_CI_DIR}/DiagnosticRegistryTests.cpp
)
target_link_libraries(diagnostic-registry-tests PRIVATE funshi_diagnostics_core)
target_include_directories(diagnostic-registry-tests PRIVATE ${SRC_DIR})
set_target_properties(diagnostic-registry-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME diagnostic-registry-tests COMMAND diagnostic-registry-tests)

# --- Pruebas headless del pool de hilos del motor -----------------------------
# El pool ejecuta cada tarea exactamente una vez, sobrevive a una tarea que
# lanza, drena lo pendiente al cerrar y espera() no vuelve antes de tiempo.
# Necesita el nucleo de diagnostico (el pool reporta los fallos por ahi).
add_executable(hilos-tests
    ${SRC_DIR}/Hilos/MotorHilos.cpp
    ${SRC_DIR}/Hilos/HiloActual.cpp
    ${FUNSHI_TESTS_CI_DIR}/HilosTests.cpp
)
target_include_directories(hilos-tests PRIVATE ${SRC_DIR})
target_link_libraries(hilos-tests PRIVATE funshi_diagnostics_core)
set_target_properties(hilos-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME hilos-tests COMMAND hilos-tests)

# --- Pruebas headless de las tareas de scripts ---------------------------------
# Trabajo en segundo plano, vuelta al hilo principal, esperas, cancelacion y
# que detener a un script espere lo suyo y no deje nada que toque su codigo.
add_executable(tareas-script-tests
    ${SRC_DIR}/Hilos/MotorHilos.cpp
    ${SRC_DIR}/Hilos/HiloActual.cpp
    ${SRC_DIR}/Hilos/TareasScript.cpp
    ${FUNSHI_TESTS_CI_DIR}/TareasScriptTests.cpp
)
target_include_directories(tareas-script-tests PRIVATE ${SRC_DIR})
target_link_libraries(tareas-script-tests PRIVATE funshi_diagnostics_core)
set_target_properties(tareas-script-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME tareas-script-tests COMMAND tareas-script-tests)
set_tests_properties(tareas-script-tests PROPERTIES TIMEOUT 60)

# --- Pruebas headless de la sesion de red ------------------------------------
# Saludo con desafio, rechazos (lleno, otra version, otro juego), desconexiones
# falsas, confiables con perdida simulada, cola llena, buffer chico y que la
# conexion aguante una pausa larga. Solo compila src/Red, todo en 127.0.0.1.
add_executable(red-sesion-tests
    ${SRC_DIR}/Red/ProtocoloRed.cpp
    ${SRC_DIR}/Red/SesionRed.cpp
    ${SRC_DIR}/Red/SocketUdp.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/red_sesion_tests.cpp
)
target_include_directories(red-sesion-tests PRIVATE ${SRC_DIR})
if(WIN32)
    target_link_libraries(red-sesion-tests PRIVATE ws2_32)
endif()
set_target_properties(red-sesion-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME red-sesion-tests COMMAND red-sesion-tests)
set_tests_properties(red-sesion-tests PROPERTIES TIMEOUT 120)

# API de red para scripts (RedScripts) sobre la sesion: entrada con clave y
# aprobacion, mensajes con tipo, canales, mensajes grandes, expulsion, ping,
# nombres y oyentes. Todo en 127.0.0.1.
add_executable(red-scripts-tests
    ${SRC_DIR}/Red/ProtocoloRed.cpp
    ${SRC_DIR}/Red/SesionRed.cpp
    ${SRC_DIR}/Red/SocketUdp.cpp
    ${SRC_DIR}/Red/RedScripts.cpp
    ${SRC_DIR}/Hilos/MotorHilos.cpp
    ${SRC_DIR}/Hilos/HiloActual.cpp
    ${SRC_DIR}/Hilos/TareasScript.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/red_scripts_tests.cpp
)
target_include_directories(red-scripts-tests PRIVATE ${SRC_DIR})
target_link_libraries(red-scripts-tests PRIVATE funshi_diagnostics_core)
find_package(Threads QUIET)
if(Threads_FOUND)
    target_link_libraries(red-scripts-tests PRIVATE Threads::Threads)
endif()
if(WIN32)
    target_link_libraries(red-scripts-tests PRIVATE ws2_32)
endif()
set_target_properties(red-scripts-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME red-scripts-tests COMMAND red-scripts-tests)
set_tests_properties(red-scripts-tests PROPERTIES TIMEOUT 180 COST 5)

# Escenas para scripts: el pedido de cambio (primero gana, por posicion,
# recargar), los avisos de carga y descarga y los datos de la partida.
add_executable(escenas-scripts-tests
    ${SRC_DIR}/Scenes/Indice/CatalogoEscenasJuego.cpp
    ${SRC_DIR}/Scenes/Indice/CambioEscenaJuego.cpp
    ${SRC_DIR}/Behaviour/AvisosEscenaScript.cpp
    ${SRC_DIR}/Behaviour/DatosPartida.cpp
    ${SRC_DIR}/Configuracion/ProjectPaths.cpp
    ${SRC_DIR}/Configuracion/UbicacionMotor.cpp
    ${SRC_DIR}/Hilos/MotorHilos.cpp
    ${SRC_DIR}/Hilos/HiloActual.cpp
    ${SRC_DIR}/Hilos/TareasScript.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/escenas_scripts_tests.cpp
)
target_include_directories(escenas-scripts-tests PRIVATE ${CMAKE_SOURCE_DIR}/External ${SRC_DIR})
target_link_libraries(escenas-scripts-tests PRIVATE funshi_diagnostics_core funshi_escena)
if(Threads_FOUND)
    target_link_libraries(escenas-scripts-tests PRIVATE Threads::Threads)
endif()
set_target_properties(escenas-scripts-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME escenas-scripts-tests COMMAND escenas-scripts-tests)

# --- Pruebas headless del formato de la barra de progreso en texto ---
# BarraProgresoTexto es header-only y puro (solo std): acotado de `hecha` a
# `[0, total]` y caso `total == 0`, sin enlazar funshi_engine.
add_executable(barra-progreso-tests
    ${FUNSHI_TESTS_CI_DIR}/BarraProgresoTextoTests.cpp
)
target_include_directories(barra-progreso-tests PRIVATE ${SRC_DIR})
set_target_properties(barra-progreso-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME barra-progreso-tests COMMAND barra-progreso-tests)

if(WIN32)
    target_compile_definitions(barra-progreso-tests PRIVATE _HAS_STD_BYTE=0)
endif()

# --- Pruebas headless del terminal emulado ---------------------------------
add_executable(terminal-emulator-tests
    ${SRC_DIR}/Terminal/TerminalEmulator.cpp
    ${FUNSHI_TESTS_CI_DIR}/TerminalEmulatorTests.cpp
)
target_include_directories(terminal-emulator-tests PRIVATE ${SRC_DIR})
set_target_properties(terminal-emulator-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME terminal-emulator-tests COMMAND terminal-emulator-tests)

# TerminalSession prueba la E/S REAL del pseudo-terminal: forkpty en POSIX y
# ConPTY en Windows. El test acota sus esperas (drenado y detener con deadline)
# y sale con 77 si ConPTY no esta disponible, por eso se registra con
# SKIP_RETURN_CODE. En Linux forkpty() requiere enlazar -lutil.
add_executable(terminal-session-tests
    ${SRC_DIR}/Terminal/TerminalSession.cpp
    ${SRC_DIR}/Terminal/TerminalSessionControl.cpp
    ${SRC_DIR}/Terminal/BufferSalidaTerminal.cpp
    ${FUNSHI_TESTS_CI_DIR}/TerminalSessionTests.cpp
)
target_include_directories(terminal-session-tests PRIVATE ${SRC_DIR})
set_target_properties(terminal-session-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
find_package(Threads QUIET)
if(Threads_FOUND)
    target_link_libraries(terminal-session-tests PRIVATE Threads::Threads)
endif()
if(UNIX AND NOT APPLE)
    target_link_libraries(terminal-session-tests PRIVATE util)
endif()
add_test(NAME terminal-session-tests COMMAND terminal-session-tests)
set_tests_properties(terminal-session-tests PROPERTIES
    SKIP_RETURN_CODE 77
    TIMEOUT 120
)

add_executable(filemanager-tests
    ${SRC_DIR}/GestorDeArchivos/GestorDeArchivos.cpp
    ${SRC_DIR}/GestorDeArchivos/File.cpp
    ${SRC_DIR}/GestorDeArchivos/Carpeta.cpp
    ${SRC_DIR}/FileManager/FileManager.cpp
    ${SRC_DIR}/FileManager/FileSystemWatcher.cpp
    ${SRC_DIR}/Events/EditorEventBus.cpp
    ${SRC_DIR}/ExcepcionesCPP/RuntimeException.cpp
    ${FUNSHI_TESTS_CI_DIR}/FileManagerTests.cpp ${FUNSHI_TESTS_CI_DIR}/FileManagerTests2.cpp
)
target_include_directories(filemanager-tests PRIVATE ${SRC_DIR}/ImGui)
set_target_properties(filemanager-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME filemanager-tests COMMAND filemanager-tests)

# Importacion de archivos que vienen de fuera del proyecto (arrastrados desde el
# explorador del sistema o pegados con Ctrl+V desde el portapapeles): la
# politica de no pisar, la copia recursiva de carpetas y los parsers de los
# formatos del portapapeles (text/uri-list de Linux y DROPFILES de Windows).
# Headless en las dos plataformas: los parsers son funciones puras y la copia
# trabaja contra carpetas temporales.
add_executable(importar-archivos-tests
    ${SRC_DIR}/GestorDeArchivos/GestorDeArchivos.cpp
    ${SRC_DIR}/GestorDeArchivos/File.cpp
    ${SRC_DIR}/GestorDeArchivos/Carpeta.cpp
    ${SRC_DIR}/FileManager/FileManager.cpp
    ${SRC_DIR}/FileManager/FileSystemWatcher.cpp
    ${FUNSHI_TESTS_CI_DIR}/ImportarArchivosTests.cpp
)
# El nucleo de diagnostico aporta RuntimeException (la lanza el arbol de
# carpetas) y su dependencia de plataforma (dbghelp en Windows).
target_link_libraries(importar-archivos-tests PRIVATE funshi_diagnostics_core)
target_include_directories(importar-archivos-tests PRIVATE ${SRC_DIR}/ImGui)
set_target_properties(importar-archivos-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME importar-archivos-tests COMMAND importar-archivos-tests)

# Importar proyecto (Configurar proyecto): copiar a la carpeta de proyectos un
# proyecto que esta en otro lugar. Headless contra carpetas temporales.
add_executable(importar-proyecto-tests ${FUNSHI_TESTS_CI_DIR}/ImportarProyectoTests.cpp)
target_link_libraries(importar-proyecto-tests PRIVATE funshi_project_core)
set_target_properties(importar-proyecto-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME importar-proyecto-tests COMMAND importar-proyecto-tests)

# Registro persistente de proyectos (proyectos.json) y ubicaciones externas.
add_executable(registro-proyectos-tests ${FUNSHI_TESTS_CI_DIR}/RegistroProyectosTests.cpp)
target_link_libraries(registro-proyectos-tests PRIVATE funshi_project_core)
set_target_properties(registro-proyectos-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME registro-proyectos-tests COMMAND registro-proyectos-tests)

# Runner de procesos sin shell (Proceso, H-3 nivel 2): round-trip de argv con
# argumentos hostiles (espacios, &, comilla, barra final, vacio) relanzando
# este mismo binario copiado a un directorio con espacios, exit codes,
# truncado del log, cwd y entorno extra. En Windows ademas la receta cruda de
# cmd.exe que usa el harvest de vcvars. Se compila Proceso.cpp directamente
# (no hace falta funshi_engine: el modulo es std + API de SO).
add_executable(proceso-tests
    ${SRC_DIR}/FileManager/Procesos/Proceso.cpp
    ${FUNSHI_TESTS_CI_DIR}/ProcesoTests.cpp
)
target_include_directories(proceso-tests PRIVATE ${SRC_DIR})
set_target_properties(proceso-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME proceso-tests COMMAND proceso-tests)

# Proyectos en git (ControlVersiones/GitProyecto): parseo de la salida de git,
# URLs y un recorrido real contra un remoto local si hay git instalado.
add_executable(git-proyecto-tests
    ${SRC_DIR}/FileManager/Procesos/Proceso.cpp
    ${SRC_DIR}/ControlVersiones/GitProyecto.cpp
    ${FUNSHI_TESTS_CI_DIR}/GitProyectoTests.cpp
)
target_include_directories(git-proyecto-tests PRIVATE ${SRC_DIR})
set_target_properties(git-proyecto-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME git-proyecto-tests COMMAND git-proyecto-tests)

# EditorConfig (JSON tolerante) tambien se prueba headless y en las tres
# plataformas: verifica round-trip y la carga ante ausencia/corrupcion.
add_executable(configuracion-tests
    ${SRC_DIR}/Configuracion/ProjectPaths.cpp
    ${SRC_DIR}/Configuracion/UbicacionMotor.cpp
    ${SRC_DIR}/Configuracion/ProjectManager.cpp
    ${SRC_DIR}/Configuracion/Proyecto/ArchivoProyecto.cpp
    ${SRC_DIR}/Configuracion/ConfigPersistence.cpp
    ${SRC_DIR}/Configuracion/EditorConfig.cpp
    ${SRC_DIR}/Configuracion/TemasGuardados.cpp
    ${FUNSHI_TESTS_CI_DIR}/EditorConfigTests.cpp ${FUNSHI_TESTS_CI_DIR}/EditorConfigTests2.cpp ${FUNSHI_TESTS_CI_DIR}/EditorConfigTests3.cpp ${FUNSHI_TESTS_CI_DIR}/EditorConfigTests4.cpp
    ${FUNSHI_TESTS_CI_DIR}/EditorConfigTests5.cpp ${FUNSHI_TESTS_CI_DIR}/EditorConfigTests6.cpp ${FUNSHI_TESTS_CI_DIR}/EditorConfigTests7.cpp ${FUNSHI_TESTS_CI_DIR}/EditorConfigTests8.cpp
)
target_link_libraries(configuracion-tests PRIVATE funshi_diagnostics_core)
target_include_directories(configuracion-tests PRIVATE ${CMAKE_SOURCE_DIR}/External ${SRC_DIR})
set_target_properties(configuracion-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME configuracion-tests COMMAND configuracion-tests)

# Indice de escenas (varias escenas por proyecto): modulo puro, se prueba
# headless sin pila grafica.
add_executable(escenas-tests
    ${SRC_DIR}/Configuracion/ProjectPaths.cpp
    ${SRC_DIR}/Configuracion/UbicacionMotor.cpp
    ${SRC_DIR}/Scenes/Indice/CatalogoEscenasJuego.cpp
    ${FUNSHI_TESTS_CI_DIR}/IndiceEscenasTests.cpp
)
target_link_libraries(escenas-tests PRIVATE funshi_diagnostics_core funshi_escena)
target_include_directories(escenas-tests PRIVATE ${CMAKE_SOURCE_DIR}/External ${SRC_DIR})
set_target_properties(escenas-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME escenas-tests COMMAND escenas-tests)

# EditorEventBus (canal tipado de GUI interna, Fase 2) se prueba headless como
# los anteriores: subscribe/publish/unsubscribe con payload declarativo, sin
# pila grafica.
add_executable(eventbus-tests
    ${SRC_DIR}/Events/EditorEventBus.cpp
    ${FUNSHI_TESTS_CI_DIR}/EditorEventBusTests.cpp
)
target_include_directories(eventbus-tests PRIVATE ${SRC_DIR})
set_target_properties(eventbus-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME eventbus-tests COMMAND eventbus-tests)

# Enlaza funshi_engine: solo existe con BUILD_ENGINE=ON (los jobs headless de
# la CI configuran sin engine y no lo piden).
if(TARGET funshi_engine)
    # Model (componente de malla) serializa el path con prefijo de longitud. Se
    # prueba headless el round-trip y, sobre todo, que un path mas largo que el
    # buffer de lectura NO desalinee el stream: regresion del core al cargar
    # escenas con paths de mas de 99 bytes (std::length_error -> abort).
    add_executable(model-serialization-tests
        ${SRC_DIR}/Configuracion/ProjectPaths.cpp
        ${SRC_DIR}/Configuracion/ProjectManager.cpp
        ${SRC_DIR}/Configuracion/Proyecto/ArchivoProyecto.cpp
        ${SRC_DIR}/Configuracion/ConfigPersistence.cpp
        ${SRC_DIR}/Objetos/Componentes/Render/Model.cpp
        ${SRC_DIR}/Configuracion/EditorConfig.cpp
        ${FUNSHI_TESTS_CI_DIR}/ModelSerializationTests.cpp
    )
    target_link_libraries(model-serialization-tests PRIVATE funshi_engine)
    target_include_directories(model-serialization-tests PRIVATE
        ${SRC_DIR}
        ${CMAKE_SOURCE_DIR}/External
    )
    set_target_properties(model-serialization-tests PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    add_test(NAME model-serialization-tests COMMAND model-serialization-tests)
endif()

# MenuModel (logica pura del menu: traduccion, observer de cambios y reset) se
# prueba headless como los demas: no depende de ImGui/GLFW.
add_executable(menu-tests
    ${SRC_DIR}/GUI/MenusGUI/MenuModel.cpp
    ${FUNSHI_TESTS_CI_DIR}/MenuModelTests.cpp
)
target_include_directories(menu-tests PRIVATE ${SRC_DIR})
target_link_libraries(menu-tests PRIVATE funshi_localizacion)
set_target_properties(menu-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME menu-tests COMMAND menu-tests)

# AssetManager (cache Flyweight de meshes CPU) tambien headless y portatil:
# rutas (AssetPath), geometria (Mesh) y el registro compartido con un loader
# artificial, sin Assimp ni pila grafica.
add_executable(assetmanager-tests
    ${SRC_DIR}/Assets/Mallas/AssetManager.cpp
    ${SRC_DIR}/Assets/Mallas/Mesh.cpp
    ${SRC_DIR}/ExcepcionesCPP/RuntimeException.cpp
    ${FUNSHI_TESTS_CI_DIR}/AssetManagerTests.cpp
)
target_include_directories(assetmanager-tests PRIVATE ${SRC_DIR})
set_target_properties(assetmanager-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME assetmanager-tests COMMAND assetmanager-tests)

# TextureManager (cache Flyweight de imagenes CPU) headless y portatil al
# igual que assetmanager-tests: registro compartido + loader artificial. Incluye
# tambien el cargador real (StbImageLoader) para comprobar el volteo vertical:
# stb_image es CPU puro, no toca la pila grafica.
add_executable(texturemanager-tests
    ${SRC_DIR}/Assets/Imagenes/TextureManager.cpp
    ${SRC_DIR}/Assets/Imagenes/StbImageLoader.cpp
    ${SRC_DIR}/ExcepcionesCPP/RuntimeException.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/External/stb_image/stb_image_impl.cpp
    ${FUNSHI_TESTS_CI_DIR}/TextureManagerTests.cpp
)
target_include_directories(texturemanager-tests PRIVATE
    ${SRC_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/External)
set_target_properties(texturemanager-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME texturemanager-tests COMMAND texturemanager-tests)

# Separacion entre el input del editor y la interfaz (headless y portatil):
# el modulo de input traduce los eventos de GLFW y no dibuja; el estado de la
# interfaz le llega por una interfaz (IEstadoInterfaz) y el dibujo de la barra
# de la orbita vive en la GUI. La prueba comprueba que la implementacion sobre
# ImGui devuelve las mismas banderas que el input leia antes, que sin contexto
# no hay captura, y que la operacion del gizmo que usa el input es la del
# gizmo (el numero persistido en la configuracion no puede cambiar).
# Necesita el contexto de ImGui (sin backends ni pila grafica) y las
# cabeceras del gizmo para comparar sus operaciones.
add_executable(editor-input-tests
    ${SRC_DIR}/ImGui/imgui.cpp
    ${SRC_DIR}/ImGui/imgui_draw.cpp
    ${SRC_DIR}/ImGui/imgui_tables.cpp
    ${SRC_DIR}/ImGui/imgui_widgets.cpp
    ${SRC_DIR}/GUI/Estado/EstadoInterfazImGui.cpp
    ${SRC_DIR}/GUI/Widgets/Widgets.cpp
    ${SRC_DIR}/GUI/Navegacion/SidebarOrbitaGUI.cpp
    ${FUNSHI_TESTS_CI_DIR}/EditorInputTests.cpp
)
target_include_directories(editor-input-tests PRIVATE
    ${SRC_DIR}
    ${SRC_DIR}/ImGui
    ${CMAKE_CURRENT_SOURCE_DIR}/ImGuizmo
)
# La barra de orbita muestra textos traducibles (Localizacion).
target_link_libraries(editor-input-tests PRIVATE funshi_localizacion)
set_target_properties(editor-input-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME editor-input-tests COMMAND editor-input-tests)

# Estructuras de datos (headless y portatil): las estructuras son cabeceras
# puras, solo se necesita RuntimeException.cpp por la jerarquia de excepciones.
# Cubre las clases verificadas/corregidas (ListaDE, ArbolEnlazado) y las
# implementadas para el motor (Heaps, ListMergeSort, ArbolBinarioEnlazado).
add_executable(estructuras-tests
    ${SRC_DIR}/ExcepcionesCPP/RuntimeException.cpp
    ${FUNSHI_TESTS_CI_DIR}/EstructurasTests.cpp
)
set_target_properties(estructuras-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME estructuras-tests COMMAND estructuras-tests)

# Geometria y logica de color del pipeline moderno (headless y portatil): solo la
# parte CPU (LineBuilder, la expansion de cada segmento al quad que dibuja el
# shader de lineas; el calculo de la recta de la guia de eje; el difuminado del
# piso; los colores efectivos del cielo degradado y la clave de identidad del
# cubemap del Skybox). No entra OpenGL ni glm a proposito, asi el layout del VAO,
# la cuenta de vertices y los extremos de la guia se pueden verificar sin pila
# grafica.
add_executable(rendering-tests
    ${SRC_DIR}/Rendering/Lineas/LineBuilder.cpp
    ${SRC_DIR}/Rendering/Lineas/GuiaEje.cpp
    ${SRC_DIR}/Rendering/Cielo/Difuminado.cpp
    ${SRC_DIR}/Rendering/Escena/ResaltadoSeleccion.cpp
    ${FUNSHI_TESTS_CI_DIR}/RenderingTests.cpp ${FUNSHI_TESTS_CI_DIR}/RenderingTests2.cpp ${FUNSHI_TESTS_CI_DIR}/RenderingTests3.cpp
    ${FUNSHI_TESTS_CI_DIR}/RenderingTests4.cpp
)
set_target_properties(rendering-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME rendering-tests COMMAND rendering-tests)

# Simulación de partículas (CPU pura): emision, cono de dispersion, integracion,
# muerte y presupuesto de particulas vivas. No toca OpenGL ni glm, asi que
# compila y corre tambien en el build sin motor.
add_executable(particulas-tests
    ${SRC_DIR}/Particulas/SistemaParticulas.cpp
    ${SRC_DIR}/Particulas/Perfil/PerfilParticula.cpp
    ${SRC_DIR}/Particulas/Perfil/LectorPerfil.cpp
    ${SRC_DIR}/Particulas/ParticulasBuilder.cpp
    ${FUNSHI_TESTS_CI_DIR}/ParticulasTests.cpp ${FUNSHI_TESTS_CI_DIR}/ParticulasTests2.cpp
)
target_include_directories(particulas-tests PRIVATE ${CMAKE_SOURCE_DIR}/External)
set_target_properties(particulas-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME particulas-tests COMMAND particulas-tests)

# Interfaz de juego nativa (CPU pura): colocacion de los widgets en pantalla
# (los nueve anclajes), busqueda por identificador, cambio de texto y de
# visibilidad, estado de interaccion con el raton y la edicion del rectangulo
# de un elemento con el raton. No toca OpenGL ni glm, asi que compila y corre
# tambien en el build sin motor.
add_executable(interfaz-ui-tests
    ${SRC_DIR}/UI/EdicionRectUI.cpp
    ${SRC_DIR}/UI/LayoutCanvas.cpp
    ${SRC_DIR}/UI/LienzoUI.cpp
    ${SRC_DIR}/UI/SistemaUI.cpp
    ${FUNSHI_TESTS_CI_DIR}/InterfazUITests.cpp
)
target_include_directories(interfaz-ui-tests PRIVATE ${CMAKE_SOURCE_DIR}/External)
set_target_properties(interfaz-ui-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME interfaz-ui-tests COMMAND interfaz-ui-tests)

# Reflexion de comportamiento (motor de SerializeField): headless y portatil.
# Cubre las macros REFLECT_*, la lectura/escritura de campos (incl. grupos
# anidados y vectores de grupos) y el round-trip binario del arbol de valores.
add_executable(scripts-tests
    ${SRC_DIR}/Behaviour/Reflection/BehaviourReflection.cpp
    ${SRC_DIR}/Behaviour/Reflection/BehaviourReflectionValores.cpp
    ${SRC_DIR}/FileManager/Procesos/Proceso.cpp
    ${SRC_DIR}/Input/InputScripts.cpp
    ${FUNSHI_TESTS_CI_DIR}/ScriptsTests.cpp ${FUNSHI_TESTS_CI_DIR}/ScriptsTests2.cpp ${FUNSHI_TESTS_CI_DIR}/ScriptsTests3.cpp ${FUNSHI_TESTS_CI_DIR}/ScriptsTests4.cpp
)
# El contrato de flags con el que se compilan los scripts C++ se verifica en
# esta suite (headless y en las tres plataformas): el test necesita el mismo
# compilador y runtime horneados que el engine, por eso recibe las definiciones.
target_compile_definitions(scripts-tests PRIVATE
    FUNSHI_CXX_COMPILER="${CMAKE_CXX_COMPILER}"
    FUNSHI_CXX_RUNTIME_FLAG="${FUNSHI_CXX_RUNTIME_FLAG}")
target_include_directories(scripts-tests PRIVATE
    ${CMAKE_SOURCE_DIR}/External)
set_target_properties(scripts-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME scripts-tests COMMAND scripts-tests)

# Runtime de scripts: valida de punta a punta el BackendCpp (compila el fuente
# de un script a .so, lo carga con dlopen y ejecuta el ciclo). Requiere un
# compilador C++ en PATH; si no hay, el test sale con SKIP (77).
# El skip es por FAMILIA de toolchain, no por SO: con MSVC hace falta el
# entorno de Visual Studio (vcvars), pero con GCC/MinGW el test corre en
# Windows igual que en Linux (H-14).
add_executable(scripts-runtime-tests
    ${SRC_DIR}/Behaviour/Reflection/BehaviourReflection.cpp
    ${SRC_DIR}/Behaviour/Reflection/BehaviourReflectionValores.cpp
    ${SRC_DIR}/Behaviour/Backends/BackendCpp.cpp
    ${SRC_DIR}/Behaviour/Backends/BackendRust.cpp
    ${SRC_DIR}/Behaviour/ManifiestoScriptsPrecompilados.cpp
    ${SRC_DIR}/Behaviour/ScriptRuntime.cpp
    ${SRC_DIR}/Hilos/MotorHilos.cpp
    ${SRC_DIR}/Hilos/HiloActual.cpp
    ${SRC_DIR}/Hilos/TareasScript.cpp
    ${SRC_DIR}/Behaviour/ScriptGameObjectServiciosTareas.cpp
    ${SRC_DIR}/Behaviour/ScriptGameObjectServiciosRed.cpp
    ${SRC_DIR}/Behaviour/ScriptGameObjectServiciosEscenas.cpp
    ${SRC_DIR}/Behaviour/ScriptGameObjectServiciosEventos.cpp
    ${SRC_DIR}/Behaviour/AvisosEscenaScript.cpp
    ${SRC_DIR}/Behaviour/EventosScript.cpp
    ${SRC_DIR}/Behaviour/DatosPartida.cpp
    ${SRC_DIR}/Red/ProtocoloRed.cpp
    ${SRC_DIR}/Red/SesionRed.cpp
    ${SRC_DIR}/Red/SocketUdp.cpp
    ${SRC_DIR}/Red/RedScripts.cpp
    ${SRC_DIR}/Configuracion/ProjectPaths.cpp
    ${SRC_DIR}/FileManager/Procesos/Proceso.cpp
    ${FUNSHI_TESTS_CI_DIR}/ScriptsRuntimeTests.cpp ${FUNSHI_TESTS_CI_DIR}/ScriptsRuntimeTests2.cpp
    ${FUNSHI_TESTS_CI_DIR}/ScriptsRuntimeTests3.cpp
)
set_target_properties(scripts-runtime-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
# The SRC_DIR/CXX_COMPILER macros normally come from the engine target; expose
# them here too para que el BackendCpp pueda compilar el script de prueba.
target_include_directories(scripts-runtime-tests PRIVATE ${SRC_DIR} ${CMAKE_SOURCE_DIR}/External)
target_link_libraries(scripts-runtime-tests PRIVATE funshi_diagnostics_core)
target_compile_definitions(scripts-runtime-tests
    PRIVATE FUNSHI_SRC_DIR="${SRC_DIR}"
            FUNSHI_CXX_COMPILER="${CMAKE_CXX_COMPILER}"
            FUNSHI_CXX_RUNTIME_FLAG="${FUNSHI_CXX_RUNTIME_FLAG}")
# dlopen/dlsym on Linux/macOS requiere -ldl (en glibc moderno esta en libc,
# pero -ldl no molesta); sin backend C fallaria con dlopen.
if(UNIX)
    target_link_libraries(scripts-runtime-tests PRIVATE ${CMAKE_DL_LIBS})
endif()
find_package(Threads QUIET)
if(Threads_FOUND)
    target_link_libraries(scripts-runtime-tests PRIVATE Threads::Threads)
endif()
if(WIN32)
    target_link_libraries(scripts-runtime-tests PRIVATE ws2_32)
endif()
add_test(NAME scripts-runtime-tests COMMAND scripts-runtime-tests)
# El test devuelve 77 cuando no hay compilador C++ (p. ej. Windows sin cl.exe
# en PATH): ctest lo reporta como SKIP en lugar de fallo.
set_tests_properties(scripts-runtime-tests PROPERTIES SKIP_RETURN_CODE 77 COST 15)

# AudioEngine (facade de audio, hilo de trabajo) headless y portatil: se monta
# con NullAudioBackend (sin dispositivo) y se prueba el contrato de la cola de
# comandos: registro de clips, handles, encolado no bloqueante, detencion,
# volumen y limpieza. Necesita hilos (El worker thread del motor).
add_executable(audio-tests
    ${SRC_DIR}/Audio/AudioEngine.cpp
    ${SRC_DIR}/Audio/GestorMusica.cpp
    ${FUNSHI_TESTS_CI_DIR}/AudioEngineTests.cpp
    ${FUNSHI_TESTS_CI_DIR}/EditorConfigStubs.cpp
)
target_include_directories(audio-tests PRIVATE ${SRC_DIR})
set_target_properties(audio-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
find_package(Threads QUIET)
if(Threads_FOUND)
    target_link_libraries(audio-tests PRIVATE Threads::Threads)
endif()
add_test(NAME audio-tests COMMAND audio-tests)

if(FUNSHI_TESTS_LOCALES)
# AudioSource (componente de fuente de sonido): testa que reproducir() sin
# motor inyectado no hace nada, y que con motor y archivo existente encole
# el comando y pase a estado sonando. Usa stubs de EditorConfig para evitar
# arrastrar la cadena completa de configuracion del proyecto.
add_executable(audio-source-tests
    ${SRC_DIR}/Audio/AudioEngine.cpp
    ${SRC_DIR}/Audio/GestorMusica.cpp
    ${SRC_DIR}/Objetos/Componentes/Audio/AudioSource.cpp
    ${FUNSHI_TESTS_LOCAL_DIR}/AudioSourceTests.cpp
    ${FUNSHI_TESTS_CI_DIR}/EditorConfigStubs.cpp
)
target_include_directories(audio-source-tests PRIVATE ${SRC_DIR})
set_target_properties(audio-source-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
find_package(Threads QUIET)
if(Threads_FOUND)
    target_link_libraries(audio-source-tests PRIVATE Threads::Threads)
endif()
add_test(NAME audio-source-tests COMMAND audio-source-tests)
endif()

# Reproductor de musica (GestorMusica) headless y portatil: la maquina de
# estados del fundido cruzado, el paso automatico a la pista siguiente y el
# bus se prueban con un backend de musica FALSO (sin audio ni hilo de trabajo).
add_executable(musica-tests
    ${SRC_DIR}/Audio/GestorMusica.cpp
    ${FUNSHI_TESTS_CI_DIR}/MusicaTests.cpp
)
target_include_directories(musica-tests PRIVATE ${SRC_DIR})
set_target_properties(musica-tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
add_test(NAME musica-tests COMMAND musica-tests)

# Prueba end-to-end del backend Java (se compila solo con FUNSHI_JAVA=ON).
if(FUNSHI_JAVA)
    find_package(JNI REQUIRED)
    find_package(Java QUIET COMPONENTS Development)
    add_executable(scripts-java-tests
        ${SRC_DIR}/Behaviour/Reflection/BehaviourReflection.cpp
        ${SRC_DIR}/Behaviour/Reflection/BehaviourReflectionValores.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendCpp.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendRust.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJava.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaCompilacion.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaCiclo.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaRegistro.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaJdk.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaNativosObjeto.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaNativosServicios.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaNativosTareas.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaNativosRed.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaNativosEscenas.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaNativosEventos.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendJavaSdkEventos.cpp
        ${SRC_DIR}/Behaviour/Backends/BackendKotlin.cpp
        ${SRC_DIR}/Behaviour/ManifiestoScriptsPrecompilados.cpp
        ${SRC_DIR}/Behaviour/ScriptRuntime.cpp
        ${SRC_DIR}/Behaviour/ScriptGameObjectServiciosRed.cpp
        ${SRC_DIR}/Behaviour/ScriptGameObjectServiciosEscenas.cpp
        ${SRC_DIR}/Behaviour/ScriptGameObjectServiciosEventos.cpp
        ${SRC_DIR}/Behaviour/AvisosEscenaScript.cpp
        ${SRC_DIR}/Behaviour/EventosScript.cpp
        ${SRC_DIR}/Behaviour/DatosPartida.cpp
        ${SRC_DIR}/Red/ProtocoloRed.cpp
        ${SRC_DIR}/Red/SesionRed.cpp
        ${SRC_DIR}/Red/SocketUdp.cpp
        ${SRC_DIR}/Red/RedScripts.cpp
        ${SRC_DIR}/Hilos/MotorHilos.cpp
        ${SRC_DIR}/Hilos/HiloActual.cpp
        ${SRC_DIR}/Hilos/TareasScript.cpp
        ${SRC_DIR}/Configuracion/ProjectPaths.cpp
        ${SRC_DIR}/FileManager/Procesos/Proceso.cpp
        ${FUNSHI_TESTS_CI_DIR}/ScriptsJavaTests.cpp ${FUNSHI_TESTS_CI_DIR}/ScriptsJavaTests2.cpp
    )
    set_target_properties(scripts-java-tests PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    target_include_directories(scripts-java-tests
        PRIVATE ${SRC_DIR} ${JNI_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR}/External)
    target_link_libraries(scripts-java-tests PRIVATE funshi_diagnostics_core)
    target_compile_definitions(scripts-java-tests PRIVATE FUNSHI_JAVA)
# GCC/Clang rechazan lambdas que capturan como punteros a funcion
# (tablaServicios()); MSVC no necesita esta marca.
    if(UNIX)
        target_compile_options(scripts-java-tests PRIVATE -fpermissive)
    endif()
    if(Java_JAVAC_EXECUTABLE)
        target_compile_definitions(scripts-java-tests
            PRIVATE FUNSHI_JAVAC_DEFAULT="${Java_JAVAC_EXECUTABLE}")
    endif()
    if(JAVA_JVM_LIBRARY)
        target_compile_definitions(scripts-java-tests
            PRIVATE FUNSHI_LIBJVM_DEFAULT="${JAVA_JVM_LIBRARY}")
    endif()
    if(UNIX)
        target_link_libraries(scripts-java-tests PRIVATE ${CMAKE_DL_LIBS})
    endif()
    find_package(Threads QUIET)
    if(Threads_FOUND)
        target_link_libraries(scripts-java-tests PRIVATE Threads::Threads)
    endif()
    if(WIN32)
        target_link_libraries(scripts-java-tests PRIVATE ws2_32)
    endif()
    add_test(NAME scripts-java-tests COMMAND scripts-java-tests)
    set_tests_properties(scripts-java-tests PROPERTIES SKIP_RETURN_CODE 77 COST 10)
    funshi_temp_propio(scripts-java-tests)

    # Pruebas end-to-end del sistema global de eventos y notificaciones de
    # colision (Bullet + EventosScript + scripts Java independientes).
    if(BUILD_ENGINE)
        add_executable(eventos-colision-java-tests
            ${FUNSHI_TESTS_CI_DIR}/EventosColisionJavaTests.cpp
        )
        target_include_directories(eventos-colision-java-tests PRIVATE
            ${SRC_DIR} ${CMAKE_SOURCE_DIR}/External)
        target_link_libraries(eventos-colision-java-tests PRIVATE funshi_engine)
        set_target_properties(eventos-colision-java-tests PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        if(WIN32)
            target_link_libraries(eventos-colision-java-tests PRIVATE ws2_32)
        endif()
        add_test(NAME eventos-colision-java-tests COMMAND eventos-colision-java-tests)
        set_tests_properties(eventos-colision-java-tests PROPERTIES SKIP_RETURN_CODE 77)
        funshi_temp_propio(eventos-colision-java-tests)
    endif()

    # Pruebas end-to-end del backend Kotlin (.kt sobre JVM compartida).
    if(BUILD_ENGINE)
        add_executable(scripts-kotlin-tests
            ${FUNSHI_TESTS_CI_DIR}/ScriptsKotlinTests.cpp
        )
        target_include_directories(scripts-kotlin-tests PRIVATE
            ${SRC_DIR} ${CMAKE_SOURCE_DIR}/External)
        target_link_libraries(scripts-kotlin-tests PRIVATE funshi_engine)
        set_target_properties(scripts-kotlin-tests PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        if(WIN32)
            target_link_libraries(scripts-kotlin-tests PRIVATE dbghelp)
            target_compile_definitions(scripts-kotlin-tests PRIVATE _HAS_STD_BYTE=0)
        endif()
        add_test(NAME scripts-kotlin-tests COMMAND scripts-kotlin-tests)
        set_tests_properties(scripts-kotlin-tests PROPERTIES COST 25)
        funshi_temp_propio(scripts-kotlin-tests)
    endif()
endif()

# Pruebas del backend Rust (.rs -> cdylib sobre ABI C).
if(BUILD_ENGINE)
    add_executable(scripts-rust-tests
        ${FUNSHI_TESTS_CI_DIR}/ScriptsRustTests.cpp
    )
    target_include_directories(scripts-rust-tests PRIVATE
        ${SRC_DIR} ${CMAKE_SOURCE_DIR}/External)
    target_link_libraries(scripts-rust-tests PRIVATE funshi_engine)
    set_target_properties(scripts-rust-tests PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    if(WIN32)
        target_link_libraries(scripts-rust-tests PRIVATE dbghelp)
        target_compile_definitions(scripts-rust-tests PRIVATE _HAS_STD_BYTE=0)
    endif()
    add_test(NAME scripts-rust-tests COMMAND scripts-rust-tests)
    set_tests_properties(scripts-rust-tests PROPERTIES COST 25)
endif()

if(WIN32)
    # dbghelp: CapturaBackTrace/SymFromAddr/SymInitialize (RuntimeException).
    # En MinGW los #pragma comment(lib) de MSVC se ignoran, hay que enlazarla.
    target_compile_definitions(diagnostic-registry-tests PRIVATE _HAS_STD_BYTE=0)
    target_link_libraries(filemanager-tests PRIVATE dbghelp)
    target_link_libraries(assetmanager-tests PRIVATE dbghelp)
    target_link_libraries(texturemanager-tests PRIVATE dbghelp)
    target_link_libraries(estructuras-tests PRIVATE dbghelp)
    target_link_libraries(configuracion-tests PRIVATE dbghelp)
    target_link_libraries(eventbus-tests PRIVATE dbghelp)
    target_link_libraries(menu-tests PRIVATE dbghelp)
    target_link_libraries(scripts-tests PRIVATE dbghelp)
    target_link_libraries(scripts-runtime-tests PRIVATE dbghelp)
    target_link_libraries(audio-tests PRIVATE dbghelp)
    # Evitar conflicto std::byte (C++17) vs typedef byte en headers Windows (rpcndr.h, etc.)
    target_compile_definitions(filemanager-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(assetmanager-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(texturemanager-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(estructuras-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(configuracion-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(eventbus-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(menu-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(scripts-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(scripts-runtime-tests PRIVATE _HAS_STD_BYTE=0)
    target_compile_definitions(audio-tests PRIVATE _HAS_STD_BYTE=0)
    # model-serialization-tests enlaza funshi_engine: con BUILD_ENGINE=OFF
    # (jobs headless de la CI) el target no existe.
    if(TARGET model-serialization-tests)
        target_link_libraries(model-serialization-tests PRIVATE dbghelp)
        target_compile_definitions(model-serialization-tests PRIVATE _HAS_STD_BYTE=0)
    endif()
endif()

endif() # NOT BUILD_RUNTIME (sin pruebas headless en el build runtime)
