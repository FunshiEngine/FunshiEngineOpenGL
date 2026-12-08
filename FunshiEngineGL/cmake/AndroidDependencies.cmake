# Configuracion de compilacion cruzada para Android NDK (OpenGL ES 3.0 + GameActivity)
if(ANDROID)
    message(STATUS "FunshiEngineGL: configurando build Android NDK (ABI=${ANDROID_ABI}, API=${ANDROID_PLATFORM})")
    set(BUILD_RUNTIME ON CACHE BOOL "" FORCE)
    set(FUNSHI_GLES3 ON CACHE BOOL "" FORCE)
    set(FUNSHI_CEF OFF CACHE BOOL "" FORCE)
    set(ENABLE_ASAN OFF CACHE BOOL "" FORCE)

    find_library(ANDROID_LOG_LIB log)
    find_library(ANDROID_LIB android)
    find_library(ANDROID_EGL_LIB EGL)
    find_library(ANDROID_GLES3_LIB GLESv3)
    find_library(ANDROID_OPENSLES_LIB OpenSLES)

    set(FUNSHI_ANDROID_LIBS
        ${ANDROID_LOG_LIB}
        ${ANDROID_LIB}
        ${ANDROID_EGL_LIB}
        ${ANDROID_GLES3_LIB}
        ${ANDROID_OPENSLES_LIB}
    )
endif()
