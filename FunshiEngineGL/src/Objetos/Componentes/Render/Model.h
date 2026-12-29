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
#ifndef MODEL_H
#define MODEL_H

#include "../Nucleo/Component.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "../../../Matematicas/StructVec3.h"

class AssetManager;
class RegistroDiagnosticos;
struct Mesh;

class Model : public Component {
 public:
  // Capa de dibujado 3D:
  //   0 = Mundo (profundidad y proyeccion principales de la camara)
  //   1 = PrimerPlano / Viewmodel (limpia profundidad + proyeccion viewmodel)
  //   2 = Overlay3D (limpia profundidad despues de PrimerPlano)
  enum class CapaDibujo : std::uint8_t {
    Mundo = 0,
    PrimerPlano = 1,
    Overlay3D = 2,
  };

  // Modo de optimizacion por impostor (cartel ortografico con mapa de normales):
  //   0 = Automatico (sigue Rendimiento.json: calidad.impostores y umbral en pantalla)
  //   1 = Siempre (reemplaza la malla 3D por su impostor horneado a cualquier distancia)
  //   2 = Nunca (dibuja siempre la malla 3D real)
  enum class ModoImpostor : std::uint8_t {
    Automatico = 0,
    Siempre = 1,
    Nunca = 2,
  };

 private:
  char filePath[4096] = ""; // path completo del asset; los demas buffers de
                            // path del editor usan 4096 (ver commit "buffers de
                            // path ampliados"). El payload de drag&drop
                            // "ARCHIVO_PATH" lleva un path de longitud
                            // arbitraria.
  std::shared_ptr<const Mesh> mesh_ = nullptr; // malla cargada (compartida via
                                               // AssetManager cuando esta
                                               // inyectada)
  std::shared_ptr<Mesh> meshDinamica_ = nullptr; // copia mutable opt-in para
                                                 // deformacion en runtime
  AssetManager* assets_ = nullptr;             // proveedor de mallas (inyectado)
  RegistroDiagnosticos* diagnosticos_ = nullptr;
  std::uint8_t capaDibujo_ = 0;                // 0 = Mundo, 1 = PrimerPlano, 2 = Overlay3D
  std::int8_t prioridadRender_ = 0;            // -8..+8: sesgo de profundidad para resolver solapamiento (mayor = delante)
  ModoImpostor modoImpostor_ = ModoImpostor::Automatico;

  // Carga la malla del path actual (llamado por setPath y por onLoaded).
  void cargarMalla();

 public:
  void setPath(std::string path);

  std::string getPath() { return std::string(filePath); }

  std::uint8_t capaDibujo() const noexcept { return capaDibujo_; }
  void setCapaDibujo(std::uint8_t capa) noexcept {
    capaDibujo_ = (capa <= 2u) ? capa : 2u;
  }
  std::int8_t prioridadRender() const noexcept { return prioridadRender_; }
  void setPrioridadRender(int prioridad) noexcept {
    if (prioridad < -8) prioridad = -8;
    if (prioridad > 8) prioridad = 8;
    prioridadRender_ = static_cast<std::int8_t>(prioridad);
  }
  bool esPrimerPlano() const noexcept { return capaDibujo_ == 1u; }
  void setPrimerPlano(bool primerPlano) noexcept {
    capaDibujo_ = primerPlano ? 1u : 0u;
  }
  ModoImpostor modoImpostor() const noexcept { return modoImpostor_; }
  void setModoImpostor(ModoImpostor modo) noexcept { modoImpostor_ = modo; }
  void setModoImpostor(std::uint8_t modo) noexcept {
    modoImpostor_ =
        (modo <= 2u) ? static_cast<ModoImpostor>(modo) : ModoImpostor::Automatico;
  }

  // Conecta el asset manager inyectado: los proximos setPath()/carga de
  // escena comparten mallas via el cache en lugar de parsear Assimp por
  // objeto.
  void setAssetManager(AssetManager* assets) noexcept { assets_ = assets; }
  void setRegistroDiagnosticos(RegistroDiagnosticos* registro) noexcept {
    diagnosticos_ = registro;
  }

  // La malla activa: dinamica si se habilito edicion en runtime, si no la
  // compartida del AssetManager (nullptr si aun no se cargo o fallo).
  const Mesh* getMesh() const {
    return meshDinamica_ ? meshDinamica_.get() : mesh_.get();
  }

  // Malla dinamica opt-in: clona la malla compartida con nuevo idInstancia y
  // revisionGeometria >= 1 para deformarla en runtime sin afectar otros objetos.
  bool esMallaDinamica() const noexcept { return meshDinamica_ != nullptr; }
  bool habilitarMallaDinamica();
  void asignarMallaDinamica(std::shared_ptr<Mesh> malla);
  std::size_t cantidadVertices() const noexcept;
  std::size_t leerVertices(float* salidaXyz, std::size_t maxVertices,
                           std::size_t* cantidadTotal = nullptr) const;
  bool actualizarVerticesDinamicos(const float* xyz,
                                   std::size_t cantidadVertices,
                                   bool recalcularNormales = true);

  // Vertices en espacio local del modelo (para construir shapes de colision).
  const std::vector<vec3>& getVertices() const;

  // Calcula la caja delimitadora en espacio local del modelo.
  bool getBoundingBox(vec3& outMin, vec3& outMax) const;

 protected:
  void serializeComponent(std::ostream* fileNamePathContentObject) override;
  void deserializeComponent(std::istream* fileNamePathContentObject) override;

  // Post-carga: intenta cargar la malla del path (si hay uno) despues de
  // deserializar el componente.
  void onLoaded(GameObject& owner) override;

 public:
};
#endif