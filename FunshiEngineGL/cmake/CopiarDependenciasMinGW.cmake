# Copia junto a un ejecutable de MinGW las DLL que necesita para arrancar.
#
# En Windows con MinGW (MSYS2) las DLL del compilador y de las bibliotecas
# instaladas con pacman (libstdc++, curl, OpenSSL, assimp, glfw, bullet y las
# que ellas cargan) viven en <msys64>/mingw64/bin. Sin ellas junto al .exe, el
# ejecutable solo arranca desde la terminal de MSYS2; desde el Explorador o
# PowerShell Windows pide la DLL que falta. Este script lee los imports del
# ejecutable con objdump, sigue las dependencias de cada DLL y copia todas las
# que encuentra en DIRECTORIOS. Las de Windows (System32, api-ms-*) se omiten.
#
# Uso (modo script, lo llama un POST_BUILD):
#   cmake -DEJECUTABLE=<exe> -DDESTINO=<carpeta> -DDIRECTORIOS=<a|b>
#         [-DOBJDUMP=<objdump>] [-DPLATAFORMA=windows+pe] -P CopiarDependenciasMinGW.cmake
# DIRECTORIOS va separado por '|' (un ';' partiria el argumento del comando).
cmake_minimum_required(VERSION 3.16)

foreach(variable EJECUTABLE DESTINO DIRECTORIOS)
    if(NOT DEFINED ${variable} OR "${${variable}}" STREQUAL "")
        message(FATAL_ERROR "CopiarDependenciasMinGW: falta -D${variable}=")
    endif()
endforeach()
if(NOT EXISTS "${EJECUTABLE}")
    message(FATAL_ERROR "CopiarDependenciasMinGW: no existe ${EJECUTABLE}")
endif()

string(REPLACE "|" ";" directorios "${DIRECTORIOS}")
# Las DLL de Windows se resuelven en System32 (al final, para que una copia en
# mingw64/bin gane) y despues se descartan: asi no aparecen como faltantes.
if(DEFINED ENV{SystemRoot})
    file(TO_CMAKE_PATH "$ENV{SystemRoot}" sistema)
    list(APPEND directorios "${sistema}/System32")
endif()
if(NOT PLATAFORMA)
    set(PLATAFORMA "windows+pe")
endif()
set(CMAKE_GET_RUNTIME_DEPENDENCIES_PLATFORM "${PLATAFORMA}")
if(PLATAFORMA STREQUAL "windows+pe")
    if(NOT OBJDUMP OR NOT EXISTS "${OBJDUMP}")
        find_program(OBJDUMP NAMES objdump x86_64-w64-mingw32-objdump HINTS ${directorios})
    endif()
    if(NOT OBJDUMP)
        message(WARNING "CopiarDependenciasMinGW: no se encontro objdump; no se copian las DLL")
        return()
    endif()
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL "objdump")
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_COMMAND "${OBJDUMP}")
endif()

file(GET_RUNTIME_DEPENDENCIES
    EXECUTABLES "${EJECUTABLE}"
    RESOLVED_DEPENDENCIES_VAR resueltas
    UNRESOLVED_DEPENDENCIES_VAR sin_resolver
    DIRECTORIES ${directorios}
    # Conjuntos de API de Windows: no son archivos reales.
    PRE_EXCLUDE_REGEXES "^[Aa][Pp][Ii]-[Mm][Ss]-.*" "^[Ee][Xx][Tt]-[Mm][Ss]-.*"
    # Lo que resuelve a la carpeta de Windows es del sistema. Con
    # PLATAFORMA=linux+elf (solo para probar el script) se copia todo.
    POST_EXCLUDE_REGEXES ".*[/\\\\][Ww][Ii][Nn][Dd][Oo][Ww][Ss][/\\\\].*"
)

get_filename_component(destino_real "${DESTINO}" REALPATH)
set(copiadas 0)
foreach(dll IN LISTS resueltas)
    get_filename_component(carpeta "${dll}" DIRECTORY)
    get_filename_component(carpeta_real "${carpeta}" REALPATH)
    if(carpeta_real STREQUAL destino_real)
        continue()  # ya esta junto al ejecutable (por ejemplo, una DLL propia)
    endif()
    file(COPY "${dll}" DESTINATION "${DESTINO}")
    math(EXPR copiadas "${copiadas} + 1")
endforeach()

# Lo que no se encontro y tampoco esta en DESTINO: el ejecutable no va a
# arrancar fuera de la terminal de MSYS2. Es aviso, no error, porque puede
# venir del sistema (una DLL de Windows que objdump no resuelve sin PATH).
set(faltan "")
foreach(dll IN LISTS sin_resolver)
    if(NOT EXISTS "${DESTINO}/${dll}")
        list(APPEND faltan "${dll}")
    endif()
endforeach()
get_filename_component(nombre "${EJECUTABLE}" NAME)
message(STATUS "CopiarDependenciasMinGW: ${copiadas} DLL junto a ${nombre}")
if(faltan)
    list(JOIN faltan ", " lista)
    message(STATUS "CopiarDependenciasMinGW: no encontradas en ${DIRECTORIOS}: ${lista}")
endif()
