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
#include "MiniAudioBackend.h"

// miniaudio se usa con su implementacion en una UNICA TU (igual que stb_image
// en IconosGUI.cpp): el header trae los decoders WAV/OGG(MP3/FLAC) embebidos.
// El define va ANTES del include para generar la implementacion aqui mismo.
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <memory>
#include <utility>
#include <iostream>
#ifdef __ANDROID__
#include <android/log.h>
#define FUNSHI_AUDIO_LOGE(...) \
    __android_log_print(ANDROID_LOG_ERROR, "FunshiAudio", __VA_ARGS__)
#define FUNSHI_AUDIO_LOGI(...) \
    __android_log_print(ANDROID_LOG_INFO, "FunshiAudio", __VA_ARGS__)
#else
#define FUNSHI_AUDIO_LOGE(...) ((void)0)
#define FUNSHI_AUDIO_LOGI(...) ((void)0)
#endif

struct MiniAudioBackend::Impl {
    ma_device dispositivo;
    bool dispositivoPropio = false;
    ma_engine motor;
    bool inicializado = false;
    int proximoId = 1;
    // Cache de efectos decodificados en RAM (ruta -> prototipo ma_sound).
    // Evita reabrir y decodificar el archivo desde disco en cada golpe;
    // reproducirArchivo clona en memoria con ma_sound_init_copy (< 0.1 ms).
    std::unordered_map<std::string, std::unique_ptr<ma_sound>> cacheEfectos;
    // id del backend -> sonido activo. miniaudio mezcla en el hilo de su
    // device; los accesos a esta estructura ocurren solo desde el hilo de
    // trabajo del AudioEngine (serializados por su cola).
    struct SonidoActivo {
        ma_sound sonido;
        bool tienePosicion = false;
        float px = 0.f, py = 0.f, pz = 0.f;
    };
    std::unordered_map<int, SonidoActivo> activas;

    // Bus de efectos: todos los efectos se cuelgan de este grupo para poder
    // variar su volumen en vivo (ambiente, alarmas, etc.) sin afectar musica.
    ma_sound_group busEfectos;
    bool busEfectosInicializado = false;
    float volumenEfectos = 1.0f;

    // Musica: el bus es un grupo de miniaudio (un "sonido" sin fuente de
    // datos) con volumen propio. Las pistas se cuelgan de el, asi que el bus
    // solo afecta a la musica y los efectos de sonido quedan fuera.
    ma_sound_group bus;
    bool busInicializado = false;
    float volumenBus = 1.0f;
    bool busSilenciado = false;
    // id de pista -> sonido de la pista. Las pistas se abren en streaming
    // (una pista de musica puede durar minutos: no se decodifica entera a
    // memoria como se hace con los efectos).
    std::unordered_map<int, ma_sound> pistas;
    int proximoIdPista = 1;
};

MiniAudioBackend::MiniAudioBackend() : impl_(new Impl()) {}

MiniAudioBackend::~MiniAudioBackend() { cerrar(); delete impl_; }

#ifdef __ANDROID__
namespace {
void callbackAudioAndroid(ma_device* dev, void* salida, const void*,
                          ma_uint32 frames) {
    auto* motor = static_cast<ma_engine*>(dev->pUserData);
    if (motor) {
        ma_engine_read_pcm_frames(motor, salida, frames, nullptr);
    }
}
}  // namespace
#endif

bool MiniAudioBackend::iniciar() {
    if (impl_->inicializado) return true;
    ma_engine_config cfg = ma_engine_config_init();
    cfg.channels = 2;
    cfg.periodSizeInMilliseconds = 10;

#ifdef __ANDROID__
    // En Android configuramos AAudio a 48 kHz (tasa nativa del FastMixer),
    // perfil de baja latencia y allowSetBufferCapacity=MA_TRUE para pedir
    // bursts de 256 frames (~5.3 ms) en lugar del buffer por defecto (~255 ms).
    ma_device_config devCfg = ma_device_config_init(ma_device_type_playback);
    devCfg.playback.format = ma_format_f32;
    devCfg.playback.channels = 2;
    devCfg.sampleRate = 48000;
    devCfg.periodSizeInFrames = 256;
    devCfg.periods = 2;
    devCfg.performanceProfile = ma_performance_profile_low_latency;
    devCfg.noPreSilencedOutputBuffer = MA_TRUE;
    devCfg.noClip = MA_TRUE;
    devCfg.aaudio.usage = ma_aaudio_usage_game;
    devCfg.aaudio.contentType = ma_aaudio_content_type_sonification;
    devCfg.aaudio.allowSetBufferCapacity = MA_TRUE;
    devCfg.dataCallback = callbackAudioAndroid;
    devCfg.pUserData = &impl_->motor;
    if (ma_device_init(nullptr, &devCfg, &impl_->dispositivo) != MA_SUCCESS) {
        // Fallback seguro si el dispositivo no admite capacidad explicita.
        devCfg.aaudio.allowSetBufferCapacity = MA_FALSE;
        devCfg.periodSizeInFrames = 0;
        if (ma_device_init(nullptr, &devCfg, &impl_->dispositivo) == MA_SUCCESS) {
            impl_->dispositivoPropio = true;
            cfg.pDevice = &impl_->dispositivo;
            cfg.noAutoStart = MA_TRUE;
        }
    } else {
        impl_->dispositivoPropio = true;
        cfg.pDevice = &impl_->dispositivo;
        cfg.noAutoStart = MA_TRUE;
    }
#endif

    const ma_result rInit = ma_engine_init(&cfg, &impl_->motor);
    if (rInit != MA_SUCCESS) {
        FUNSHI_AUDIO_LOGE("ma_engine_init fallo (codigo=%d)", static_cast<int>(rInit));
        if (impl_->dispositivoPropio) {
            ma_device_uninit(&impl_->dispositivo);
            impl_->dispositivoPropio = false;
        }
        return false;
    }
    if (impl_->dispositivoPropio) {
        const ma_result rStartDev = ma_device_start(&impl_->dispositivo);
        if (rStartDev != MA_SUCCESS) {
            FUNSHI_AUDIO_LOGE("ma_device_start fallo (codigo=%d)", static_cast<int>(rStartDev));
            ma_engine_uninit(&impl_->motor);
            ma_device_uninit(&impl_->dispositivo);
            impl_->dispositivoPropio = false;
            return false;
        }
        FUNSHI_AUDIO_LOGI(
            "MiniAudioBackend inicializado (baja latencia: sr=%u, period=%u frames)",
            static_cast<unsigned>(impl_->dispositivo.sampleRate),
            static_cast<unsigned>(impl_->dispositivo.playback.internalPeriodSizeInFrames));
    } else {
        FUNSHI_AUDIO_LOGI("MiniAudioBackend inicializado correctamente");
    }
    impl_->inicializado = true;

    // El bus de musica: un grupo de miniaudio, que es un sonido sin fuente de
    // datos. Sin el, las pistas no tendrian un volumen conjunto.
    ma_sound_group_config cfgGrupo = ma_sound_group_config_init_2(&impl_->motor);
    if (ma_sound_group_init_ex(&impl_->motor, &cfgGrupo, &impl_->bus) != MA_SUCCESS) {
        if (impl_->dispositivoPropio) ma_device_stop(&impl_->dispositivo);
        ma_engine_uninit(&impl_->motor);
        if (impl_->dispositivoPropio) {
            ma_device_uninit(&impl_->dispositivo);
            impl_->dispositivoPropio = false;
        }
        impl_->inicializado = false;
        return false;
    }
    impl_->busInicializado = true;
    aplicarVolumenBus();

    // Bus independiente de efectos de sonido.
    ma_sound_group_config cfgEfectos = ma_sound_group_config_init_2(&impl_->motor);
    if (ma_sound_group_init_ex(&impl_->motor, &cfgEfectos, &impl_->busEfectos) == MA_SUCCESS) {
        impl_->busEfectosInicializado = true;
        ma_sound_group_set_volume(&impl_->busEfectos, impl_->volumenEfectos);
    }
    return true;
}

void MiniAudioBackend::cerrar() {
    if (!impl_->inicializado) return;
    limpiarCacheEfectos();
    // Las pistas se cierran antes que el bus: estan colgadas de el.
    for (auto& [id, pista] : impl_->pistas) {
        ma_sound_stop(&pista);
        ma_sound_uninit(&pista);
    }
    impl_->pistas.clear();
    if (impl_->busEfectosInicializado) {
        ma_sound_group_uninit(&impl_->busEfectos);
        impl_->busEfectosInicializado = false;
    }
    if (impl_->busInicializado) {
        ma_sound_group_uninit(&impl_->bus);
        impl_->busInicializado = false;
    }
    if (impl_->dispositivoPropio) {
        ma_device_stop(&impl_->dispositivo);
    }
    ma_engine_uninit(&impl_->motor);
    if (impl_->dispositivoPropio) {
        ma_device_uninit(&impl_->dispositivo);
        impl_->dispositivoPropio = false;
    }
    impl_->inicializado = false;
}

void MiniAudioBackend::limpiarCacheEfectos() {
    if (!impl_->inicializado) {
        impl_->cacheEfectos.clear();
        return;
    }
    detenerTodo();
    for (auto& [ruta, proto] : impl_->cacheEfectos) {
        if (proto) ma_sound_uninit(proto.get());
    }
    impl_->cacheEfectos.clear();
}

int MiniAudioBackend::reproducirArchivo(const std::string& ruta, float volumen,
                                        bool bucle, const float* posicion) {
    if (ruta.empty()) return 0;
    // El comando Iniciar se encola de forma asincronica en el ctor de
    // AudioEngine; si el hilo de audio aun no lo ha procesado, inicializar
    // de forma sincronica aqui evita que el primer Reproducir se pierda por
    // condicion de carrera (impl_->inicializado == false).
    if (!impl_->inicializado && !iniciar()) return 0;

    // Cache de efectos decodificados: el archivo se lee y decodifica de disco
    // UNA sola vez; las reproducciones clonan desde RAM con ma_sound_init_copy.
    ma_sound* prototipo = nullptr;
    auto itCache = impl_->cacheEfectos.find(ruta);
    if (itCache != impl_->cacheEfectos.end()) {
        prototipo = itCache->second.get();
    } else {
        auto nuevoProto = std::make_unique<ma_sound>();
        const ma_result rProto = ma_sound_init_from_file(
            &impl_->motor, ruta.c_str(), MA_SOUND_FLAG_DECODE, nullptr,
            nullptr, nuevoProto.get());
        if (rProto != MA_SUCCESS) {
            FUNSHI_AUDIO_LOGE("ma_sound_init_from_file fallo (%d) para '%s'",
                              static_cast<int>(rProto), ruta.c_str());
            std::cerr << "[Audio] MiniAudioBackend::reproducirArchivo: no se pudo "
                         "inicializar sonido desde '" << ruta << "'\n";
            return 0;
        }
        prototipo = nuevoProto.get();
        impl_->cacheEfectos.emplace(ruta, std::move(nuevoProto));
    }

    // El ma_sound se construye directo en su slot del mapa: copiar un ma_sound
    // por valor en C++ no es valido; ma_sound_init_copy enlaza el nuevo nodo
    // compartiendo el buffer PCM ya decodificado en memoria.
    const int id = impl_->proximoId++;
    auto& activo = impl_->activas[id];
    ma_sound& sonido = activo.sonido;
    const ma_uint32 flagsCopia =
        posicion ? 0u : static_cast<ma_uint32>(MA_SOUND_FLAG_NO_SPATIALIZATION);
    ma_sound_group* grupoEfectos =
        impl_->busEfectosInicializado ? &impl_->busEfectos : nullptr;
    const ma_result rLoad = ma_sound_init_copy(
        &impl_->motor, prototipo, flagsCopia, grupoEfectos, &sonido);
    if (rLoad != MA_SUCCESS) {
        impl_->activas.erase(id);
        FUNSHI_AUDIO_LOGE("ma_sound_init_copy fallo (%d) para '%s'",
                          static_cast<int>(rLoad), ruta.c_str());
        return 0;
    }
    ma_sound_set_volume(&sonido, volumen);
    ma_sound_set_looping(&sonido, bucle ? MA_TRUE : MA_FALSE);
    if (posicion) {
        // Sonido espacial (3D): se ubica en el mundo y se atenuara segun la
        // distancia al listener (la camara activa).
        ma_sound_set_position(&sonido, posicion[0], posicion[1], posicion[2]);
        ma_sound_set_attenuation_model(&sonido, ma_attenuation_model_inverse);
        ma_sound_set_min_distance(&sonido, kDistanciaMinima);
        ma_sound_set_max_distance(&sonido, kDistanciaMaxima);
        ma_sound_set_rolloff(&sonido, kRolloff);
        activo.tienePosicion = true;
        activo.px = posicion[0];
        activo.py = posicion[1];
        activo.pz = posicion[2];
    } else {
        // Sonido global (2D): sin spatializacion, suena igual desde cualquier
        // punto de la escena.
        ma_sound_set_spatialization_enabled(&sonido, MA_FALSE);
    }
    const ma_result rStart = ma_sound_start(&sonido);
    if (rStart != MA_SUCCESS) {
        ma_sound_uninit(&sonido);
        impl_->activas.erase(id);
        FUNSHI_AUDIO_LOGE("ma_sound_start fallo (%d) para '%s'",
                          static_cast<int>(rStart), ruta.c_str());
        std::cerr << "[Audio] MiniAudioBackend::reproducirArchivo: ma_sound_start "
                     "fallo para '" << ruta << "'\n";
        return 0;
    }
    return id;
}

void MiniAudioBackend::detener(int id) {
    const auto it = impl_->activas.find(id);
    if (it == impl_->activas.end()) return;
    ma_sound_stop(&it->second.sonido);
    ma_sound_uninit(&it->second.sonido);
    impl_->activas.erase(it);
}

void MiniAudioBackend::detenerTodo() {
    for (auto& [id, activo] : impl_->activas) {
        ma_sound_stop(&activo.sonido);
        ma_sound_uninit(&activo.sonido);
    }
    impl_->activas.clear();
}

void MiniAudioBackend::setVolumenMaestro(float volumen) {
    if (impl_->inicializado) ma_engine_set_volume(&impl_->motor, volumen);
}

void MiniAudioBackend::setVolumenEfectos(float volumen) {
    const float acotado = (volumen < 0.0f) ? 0.0f : volumen;
    impl_->volumenEfectos = acotado;
    if (impl_->busEfectosInicializado) {
        ma_sound_group_set_volume(&impl_->busEfectos, acotado);
    }
}

void MiniAudioBackend::setVolumenSonido(int id, float volumen) {
    const auto it = impl_->activas.find(id);
    if (it == impl_->activas.end()) return;
    const float acotado = (volumen < 0.0f) ? 0.0f : volumen;
    ma_sound_set_volume(&it->second.sonido, acotado);
}

void MiniAudioBackend::setAtenuacionSonido(int id, float distMin, float rolloff,
                                           float distMax) {
    const auto it = impl_->activas.find(id);
    if (it == impl_->activas.end()) return;
    const float dMin = (distMin > 0.01f) ? distMin : 0.01f;
    const float r = (rolloff >= 0.0f) ? rolloff : 0.0f;
    const float dMax = (distMax > dMin) ? distMax : (dMin + 1.0f);
    ma_sound_set_attenuation_model(&it->second.sonido, ma_attenuation_model_inverse);
    ma_sound_set_min_distance(&it->second.sonido, dMin);
    ma_sound_set_rolloff(&it->second.sonido, r);
    ma_sound_set_max_distance(&it->second.sonido, dMax);
}

void MiniAudioBackend::despachar(float) {
    if (impl_->activas.empty()) return;
    for (auto it = impl_->activas.begin(); it != impl_->activas.end();) {
        if (ma_sound_at_end(&it->second.sonido)) {
            ma_sound_uninit(&it->second.sonido);
            it = impl_->activas.erase(it);
        } else {
            ++it;
        }
    }
}

// ---------------------------------------------------------------------------
// Musica
// ---------------------------------------------------------------------------

int MiniAudioBackend::abrirPista(const std::string& ruta) {
    if (!impl_->inicializado || !impl_->busInicializado || ruta.empty()) return 0;

    // Mismo motivo que reproducirArchivo: la pista se inicializa directo en el
    // mapa (copiar un ma_sound deja el nodo del grafo apuntando al original,
    // que muere al salir de la funcion).
    const int id = impl_->proximoIdPista++;
    ma_sound& pista = impl_->pistas[id];
    // MA_SOUND_FLAG_STREAM: la pista se decodifica sobre la marcha. Los
    // efectos usan MA_SOUND_FLAG_DECODE (todo a memoria) porque son cortos;
    // una pista de musica puede durar minutos y no caben en memoria
    // decodificadas.
    if (ma_sound_init_from_file(&impl_->motor, ruta.c_str(),
                                MA_SOUND_FLAG_STREAM, &impl_->bus, nullptr,
                                &pista) != MA_SUCCESS) {
        impl_->pistas.erase(id);
        return 0;
    }
    return id;
}

void MiniAudioBackend::cerrarPista(int id) {
    const auto it = impl_->pistas.find(id);
    if (it == impl_->pistas.end()) return;
    ma_sound_stop(&it->second);
    ma_sound_uninit(&it->second);
    impl_->pistas.erase(it);
}

bool MiniAudioBackend::reproducirPista(int id, float volumen) {
    const auto it = impl_->pistas.find(id);
    if (it == impl_->pistas.end()) return false;
    ma_sound_set_volume(&it->second, volumen);
    if (ma_sound_start(&it->second) != MA_SUCCESS) return false;
    return true;
}

void MiniAudioBackend::detenerPista(int id) {
    const auto it = impl_->pistas.find(id);
    if (it == impl_->pistas.end()) return;
    ma_sound_stop(&it->second);
}

void MiniAudioBackend::volumenPista(int id, float volumen) {
    const auto it = impl_->pistas.find(id);
    if (it == impl_->pistas.end()) return;
    ma_sound_set_volume(&it->second, volumen);
}

void MiniAudioBackend::fijarBuclePista(int id, bool bucle) {
    const auto it = impl_->pistas.find(id);
    if (it == impl_->pistas.end()) return;
    ma_sound_set_looping(&it->second, bucle ? MA_TRUE : MA_FALSE);
}

void MiniAudioBackend::volumenBus(float volumen) {
    impl_->volumenBus = volumen;
    aplicarVolumenBus();
}

void MiniAudioBackend::silenciarBus(bool silenciado) {
    impl_->busSilenciado = silenciado;
    aplicarVolumenBus();
}

// El silencio se aplica al alza: el bus queda a volumen 0 sin perder el
// volumen que el usuario habia pedido.
void MiniAudioBackend::aplicarVolumenBus() {
    if (!impl_->busInicializado) return;
    const float efectivo = impl_->busSilenciado ? 0.0f : impl_->volumenBus;
    ma_sound_group_set_volume(&impl_->bus, efectivo);
}

EstadoPista MiniAudioBackend::estadoPista(int id) {
    const auto it = impl_->pistas.find(id);
    if (it == impl_->pistas.end()) return EstadoPista::Detenida;
    if (ma_sound_at_end(&it->second)) return EstadoPista::Terminada;
    return ma_sound_is_playing(&it->second) ? EstadoPista::Reproduciendo
                                            : EstadoPista::Detenida;
}

float MiniAudioBackend::posicionPista(int id) {
    const auto it = impl_->pistas.find(id);
    if (it == impl_->pistas.end()) return 0.0f;
    ma_uint64 cursor = 0;
    if (ma_sound_get_cursor_in_pcm_frames(&it->second, &cursor) != MA_SUCCESS)
        return 0.0f;
    const ma_uint32 tasa = ma_engine_get_sample_rate(&impl_->motor);
    if (tasa == 0) return 0.0f;
    return static_cast<float>(cursor) / static_cast<float>(tasa);
}

float MiniAudioBackend::duracionPista(int id) {
    const auto it = impl_->pistas.find(id);
    if (it == impl_->pistas.end()) return 0.0f;
    ma_uint64 largo = 0;
    // Una pista en streaming puede no conocer su largo hasta que el
    // decodificador ha leido bastante: si no lo sabe, se informa 0.
    if (ma_sound_get_length_in_pcm_frames(&it->second, &largo) != MA_SUCCESS)
        return 0.0f;
    const ma_uint32 tasa = ma_engine_get_sample_rate(&impl_->motor);
    if (tasa == 0) return 0.0f;
    return static_cast<float>(largo) / static_cast<float>(tasa);
}

void MiniAudioBackend::setPosicionSonido(int id, float x, float y, float z) {
    const auto it = impl_->activas.find(id);
    if (it == impl_->activas.end()) return;
    it->second.tienePosicion = true;
    it->second.px = x;
    it->second.py = y;
    it->second.pz = z;
    ma_sound_set_position(&it->second.sonido, x, y, z);
}

void MiniAudioBackend::setListenerPosition(float x, float y, float z) {
    if (impl_->inicializado)
        ma_engine_listener_set_position(&impl_->motor, 0, x, y, z);
}

void MiniAudioBackend::setListenerOrientacion(float fx, float fy, float fz,
                                              float ux, float uy, float uz) {
    if (!impl_->inicializado) return;
    ma_engine_listener_set_direction(&impl_->motor, 0, fx, fy, fz);
    ma_engine_listener_set_world_up(&impl_->motor, 0, ux, uy, uz);
}