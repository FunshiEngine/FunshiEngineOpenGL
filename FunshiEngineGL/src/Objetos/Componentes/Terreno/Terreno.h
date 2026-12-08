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
#ifndef OBJETOS_TERRENO_H
#define OBJETOS_TERRENO_H

#include <array>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "../Nucleo/Component.h"

namespace funshi::assets {
struct DatosTerrenoAsset;
struct ParametrosGeneracionTerreno;
}  // namespace funshi::assets

class GameObject;

// Mapas de datos del terreno, para saber que cambio.
enum class MapaTerreno { Alturas = 0, Pintura = 1, Huecos = 2 };

// Rectangulo de vertices del heightmap (inclusivo) que cambio.
struct RegionTerreno {
    int x0 = 0;
    int z0 = 0;
    int x1 = -1;
    int z1 = -1;
    bool vacia() const { return x1 < x0 || z1 < z0; }
    void unir(const RegionTerreno& otra);
};

// Capa de pintura del terreno. El splatmap del .ftern guarda en cada texel un
// peso por capa (canal i = capa i; los pesos suman 255). Sin textura, la capa
// pinta su color; con textura, el color la tine.
struct CapaTerreno {
    std::string nombre;
    float color[3] = {1.0f, 1.0f, 1.0f};
    std::string rutaTextura;      // absoluta en memoria, relativa en la escena
    float tamanoTextura = 8.0f;   // unidades del mundo que cubre una repeticion
    std::string rutaNormal;       // normal map tangente opcional (absoluta en memoria)
    float fuerzaNormal = 1.0f;    // intensidad del relieve normal [0..2]
    bool antiTiling = false;      // muestreo estocastico (Heitz & Neyret)
};

// Capas y pintura juntas, para deshacer agregar o quitar una capa (quitarla
// mueve los canales del splatmap).
struct EstadoCapasTerreno {
    std::vector<CapaTerreno> capas;
    bool conPintura = false;
    int canalesSplat = 4;
    std::vector<std::uint8_t> splatmap;
};

// Terreno estilo Unity: el componente vive en el GameObject y los datos
// pesados (alturas de 16 bits, splatmap, huecos) en un archivo .ftern del
// proyecto, el mismo formato que generan FunshiEngineAssets y la CLI.
//
// El terreno ocupa, en el espacio local del objeto, x en [0, ancho],
// z en [0, largo] e y en [0, alto]: el Transform lo ubica, rota y escala.
//
// Cada cambio en los datos sube una revision (alturas, pintura, huecos o
// capas): el renderer y el collider comparan su copia con la revision y solo
// rehacen lo que cambio. Los datos modificados se escriben en el .ftern al
// guardar la escena.
class Terreno : public Component {
public:
    // Capas de un terreno nuevo (pasto, roca, arena y nieve: los canales que
    // pinta el generador) y tope de la lista.
    static constexpr int kCapasIniciales = 4;
    static constexpr int kCapasMax = 256;
    // Canales del splatmap para una cantidad de capas: de a grupos de 4.
    static int canalesPara(int capas) { return capas <= 4 ? 4 : (capas + 3) / 4 * 4; }

    Terreno();
    ~Terreno() override;

    // --- Datos (.ftern) ------------------------------------------------------
    const std::string& getRutaDatos() const { return rutaDatos_; }
    // Cambia la ruta del .ftern sin releerlo (el archivo se movio o se
    // renombro). Si el terreno todavia no tenia datos, los lee de ahi.
    void setRutaDatos(const std::string& ruta);
    // Lee el .ftern. Si falla, el terreno queda sin datos y el motivo en
    // getUltimoError(); la ruta se conserva para reintentar.
    bool cargarDatos(const std::string& ruta);
    // Escribe los datos actuales en su .ftern (o en otro, que pasa a ser el
    // suyo).
    bool guardarDatos();
    bool guardarDatosComo(const std::string& ruta);
    // Genera un terreno procedural (ruido, erosion y pintura automatica) y lo
    // guarda en rutaDestino.
    bool generar(const funshi::assets::ParametrosGeneracionTerreno& parametros,
                 const std::string& rutaDestino);
    // Terreno plano de la resolucion dada (2^n + 1), a la altura normalizada
    // indicada, pintado con la primera capa.
    bool crearPlano(int resolucion, float ancho, float alto, float largo,
                    float alturaNormalizada, const std::string& rutaDestino);
    // Cambia la cantidad de vertices por lado (2^n + 1) remuestreando las
    // alturas y los huecos; la pintura no cambia (tiene su propia
    // resolucion). false sin datos o con una resolucion invalida (motivo en
    // getUltimoError()).
    bool cambiarResolucion(int resolucion);
    // Copia de los datos para deshacer un cambio que reemplaza el mapa entero.
    std::shared_ptr<const funshi::assets::DatosTerrenoAsset> copiaDatos() const;
    // Vuelve a una copia de copiaDatos(), sin cambiar la ruta del .ftern.
    void restaurarDatos(const funshi::assets::DatosTerrenoAsset& datos);
    bool tieneDatos() const;
    const funshi::assets::DatosTerrenoAsset* datos() const { return datos_.get(); }
    // Acceso para los pinceles: despues de tocar los datos hay que avisar con
    // marcarModificado.
    funshi::assets::DatosTerrenoAsset* datosEditables() { return datos_.get(); }
    // Cambio en todo el mapa: el renderer y el collider lo rehacen entero.
    void marcarModificado(bool alturas, bool pintura, bool huecos);
    // Cambio en una region (vertices del heightmap): el renderer y el collider
    // rehacen solo esa parte.
    void marcarRegion(const RegionTerreno& region, bool alturas, bool pintura, bool huecos);
    // Region que cubre todos los cambios del mapa posteriores a la revision
    // `vista`. false si hay que rehacer el mapa entero (un cambio completo o
    // uno que ya salio del registro).
    bool regionDesde(MapaTerreno mapa, std::uint64_t vista, RegionTerreno& region) const;
    bool tieneCambiosSinGuardar() const { return sinGuardar_; }
    const std::string& getUltimoError() const { return ultimoError_; }

    // --- Medidas (espacio local) --------------------------------------------
    float ancho() const;
    float alto() const;
    float largo() const;
    int resolucion() const;
    // Cambia el tamano en el mundo sin tocar las alturas normalizadas.
    void setTamano(float ancho, float alto, float largo);

    // --- Consultas (espacio local) -------------------------------------------
    // Altura interpolada (bilineal) en (x, z). Fuera del terreno vale la del
    // borde mas cercano; 0 sin datos.
    float alturaEn(float x, float z) const;
    // Normal de la superficie en (x, z), normalizada.
    std::array<float, 3> normalEn(float x, float z) const;
    // true si (x, z) cae en una celda marcada como hueco.
    bool esHuecoEn(float x, float z) const;
    // Capa con mas peso en (x, z); -1 sin datos.
    int capaDominanteEn(float x, float z) const;

    // --- Capas (TerrenoCapas.cpp) --------------------------------------------
    // Lista sin cupo fijo (hasta kCapasMax), con al menos una capa. El
    // splatmap tiene un canal por capa, en grupos de 4: agregar o quitar una
    // capa reacomoda los canales y marca la pintura entera como cambiada.
    int cantidadCapas() const { return static_cast<int>(capas_.size()); }
    const std::vector<CapaTerreno>& capas() const { return capas_; }
    // El indice se acota a la lista.
    const CapaTerreno& capa(int indice) const;
    // Agrega una capa al final (sin peso en ningun lado). Devuelve su indice
    // o -1 si ya hay kCapasMax.
    int agregarCapa(const CapaTerreno& capa);
    // Capa nueva con un nombre y un color que no repiten los de la lista.
    CapaTerreno capaNueva() const;
    // Quita la capa: su peso pasa a las demas en proporcion (o a la primera
    // si era la unica pintada ahi). false si es la ultima o el indice no vale.
    bool quitarCapa(int indice);
    // Ajusta la cantidad agregando capas nuevas o quitando las del final.
    void setCantidadCapas(int cantidad);
    void setCapaNombre(int indice, const std::string& nombre);
    void setCapaColor(int indice, float r, float g, float b);
    void setCapaTextura(int indice, const std::string& ruta);
    void setCapaTamanoTextura(int indice, float tamano);
    void setCapaNormal(int indice, const std::string& ruta);
    void setCapaFuerzaNormal(int indice, float fuerza);
    void setCapaAntiTiling(int indice, bool activar);
    // Captura y restaura las capas (con la pintura si conPintura) para
    // deshacer. Restaurar con la pintura la reemplaza entera.
    EstadoCapasTerreno estadoCapas(bool conPintura) const;
    void restaurarCapas(const EstadoCapasTerreno& estado);

    // --- Dibujo --------------------------------------------------------------
    // Distancia hasta la que se ve el detalle completo (CDLOD). 0 = automatica.
    float getDistanciaDetalle() const { return distanciaDetalle_; }
    void setDistanciaDetalle(float distancia);
    // Contraste de mezcla por altura entre capas (0 = mezcla lineal, >0 = height-based splatting).
    float getContrasteMezcla() const { return contrasteMezcla_; }
    void setContrasteMezcla(float contraste);

    std::uint64_t revisionAlturas() const { return revisionAlturas_; }
    std::uint64_t revisionPintura() const { return revisionPintura_; }
    std::uint64_t revisionHuecos() const { return revisionHuecos_; }
    std::uint64_t revisionCapas() const { return revisionCapas_; }

    void onLoaded(GameObject& dueno) override;

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    std::string rutaDatos_;
    std::unique_ptr<funshi::assets::DatosTerrenoAsset> datos_;
    std::string ultimoError_;
    bool sinGuardar_ = false;
    std::vector<CapaTerreno> capas_;
    float distanciaDetalle_ = 0.0f;
    float contrasteMezcla_ = 0.0f;
    std::uint64_t revisionAlturas_ = 1;
    std::uint64_t revisionPintura_ = 1;
    std::uint64_t revisionHuecos_ = 1;
    std::uint64_t revisionCapas_ = 1;

    // Ultimos cambios por region de cada mapa. Un consumidor que vio la
    // revision `base` o una posterior puede rehacer solo la union de los
    // cambios que le faltan.
    struct RegistroCambios {
        std::uint64_t base = 1;
        std::deque<std::pair<std::uint64_t, RegionTerreno>> cambios;
    };
    static constexpr std::size_t kCambiosRegistrados = 256;
    RegistroCambios registros_[3];

    std::uint64_t& revision(MapaTerreno mapa);
    std::uint64_t revision(MapaTerreno mapa) const;
    void cambioCompleto(MapaTerreno mapa);

    void asignarDatos(std::unique_ptr<funshi::assets::DatosTerrenoAsset> datos,
                      const std::string& ruta);
    // Agranda el splatmap si tiene menos canales que capas (un .ftern de 4
    // canales en una escena con mas capas). true si lo cambio.
    bool ajustarCanales();
    // Reacomoda el splatmap a `canales` por texel (multiplo de 4).
    void reacomodarCanales(int canales);
    // Celda (x, z) del heightmap bajo un punto local; false fuera del terreno.
    bool celdaEn(float x, float z, float& fx, float& fz) const;
};

#endif  // OBJETOS_TERRENO_H
