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
#include "SettingsAudioSource.h"
#include "../../Tema/TemaEditor.h"

#include "../../../Audio/AudioEngine.h"
#include "../../../Audio/ExtensionesAudio.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Audio/AudioSource.h"

#include <imgui.h>
#include <iostream>
#include <string>
#include "../../../Localizacion/Localizacion.h"
#include "../../../Herramientas/IconosGUI/IconosGUI.h"
#include "../CambioPanel.h"
#include "../../Widgets/Widgets.h"

#include <filesystem>

using Localizacion::Texto;

SettingsAudioSource::SettingsAudioSource(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(AudioSource).name())), gameObject(gameObject) {}

void SettingsAudioSource::asignarClip(const std::string& ruta) {
    AudioSource* source = objetivo<AudioSource>(gameObject);
    if (!source || ruta == source->getRutaClip()) return;
    // Se filtra aqui y no en el componente: el componente guarda cualquier
    // cadena porque todas las rutas se serializan, y el formato solo importa
    // al elegir el archivo que se va a reproducir. Una ruta vacia lo quita.
    if (!ruta.empty() && !esArchivoAudio(ruta)) {
        std::cerr << "[Audio] el archivo arrastrado no es un formato de "
                     "audio (wav/ogg/mp3/flac); ruta sin asignar: "
                  << ruta << std::endl;
        return;
    }
    auto buscar = CambioPanel::localizador(
        contexto_.editor, contexto_.objeto ? contexto_.objeto : gameObject, source,
        [](GameObject* o) -> Component* { return o->getComponent<AudioSource>(); });
    const std::string anterior = source->getRutaClip();
    auto fijar = [buscar](const std::string& valor) {
        if (auto* a = dynamic_cast<AudioSource*>(buscar())) a->setRutaClip(valor);
    };
    CambioPanel::ejecutar(contexto_.editor, "Cambiar el audio",
                          [fijar, ruta]() { fijar(ruta); },
                          [fijar, anterior]() { fijar(anterior); });
}

void SettingsAudioSource::showDataComponent() {
    AudioSource* source = objetivo<AudioSource>(gameObject);
    if (!source) return;
    using Localizacion::tr;

    // El archivo es un campo con icono: se le suelta un audio del explorador
    // (igual que los scripts) o el boton redondo abre la lista de audios del
    // proyecto. El componente guarda la ruta y el motor reproduce ese archivo.
    const std::string ruta = source->getRutaClip();
    const std::string nombre = std::filesystem::path(ruta).filename().string();
    Widgets::CampoObjeto campo;
    campo.nombre = nombre.c_str();
    campo.nombreVacio = tr(Texto::NingunAudio);
    campo.detalle = ruta.c_str();
    if (contexto_.iconos && !ruta.empty())
        campo.icono = contexto_.iconos->getIconoPorExtension(SelectorArchivoProyecto::extension(ruta));
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto(tr(Texto::Audio), campo);
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* rutaSoltada = static_cast<const char*>(payload->Data);
            if (rutaSoltada && *rutaSoltada) asignarClip(rutaSoltada);
        }
        ImGui::EndDragDropTarget();
    }
    if (accion.elegir)
        selector_.abrir(contexto_, [](const std::string& r) { return esArchivoAudio(r); });
    SelectorArchivoProyecto::Textos textos;
    textos.pista = tr(Texto::BuscarArchivo);
    textos.vacia = tr(Texto::SinArchivosEnProyecto);
    textos.ninguno = tr(Texto::NingunAudio);
    std::string elegida;
    if (selector_.dibujar(contexto_, ruta, textos, elegida)) asignarClip(elegida);

    float volume = source->getVolume();
    if (Widgets::campoFloat(tr(Texto::Volumen), &volume, 0.005f, 0.f, 1.f))
        source->setVolume(volume);

    bool espacial = source->isEspacial();
    if (Widgets::casilla(tr(Texto::Espacial3D), &espacial)) source->setEspacial(espacial);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", tr(Texto::CuandoEstaDesactivadoSuenaGlobal));

    bool loop = source->isLoop();
    if (Widgets::casilla(tr(Texto::Bucle), &loop)) source->setLoop(loop);

    bool autoPlay = source->isReproduccionAutomatica();
    if (Widgets::casilla(tr(Texto::ReproducirAlActivar), &autoPlay))
        source->setReproduccionAutomatica(autoPlay);

    // La escena inyecta el motor; sin motor (inspector aislado) los botones se
    // muestran deshabilitados. Si el componente aun no tiene motor (modo
    // editor, antes de entrar en play), se comparte el motor del inspector
    // para que Reproducir/Detener funcionen sin tener que entrar en play.
    if (!source->getMotor() && motor)
        source->setMotor(motor);

    const char* botones[2] = {tr(source->isReproduciendo() ? Texto::Detener : Texto::Reproducir),
                              tr(Texto::DetenerTodo)};
    const int apretado = Widgets::filaBotones(botones, 2, motor == nullptr);
    if (apretado == 0) {
        if (source->isReproduciendo()) source->detener();
        else source->reproducir();
    } else if (apretado == 1 && motor) {
        motor->detenerTodo();
    }
}
