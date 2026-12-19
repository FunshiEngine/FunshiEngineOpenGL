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
#include "Tilemap.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <fstream>

#include "../../../Assets/Mallas/Mesh.h"
#include "../../../Configuracion/EditorConfig.h"

namespace {
// Marcador y version del payload binario.
// v1 = ruta del tileset, numero de capas y, por capa, nombre, flags, dims, ids.
// v2 = agrega transform local por capa (posicion[3], rotacionZ, escala[2]).
const char kTilemapMagic[4] = {'F', 'T', 'M', '1'};
const std::uint32_t kTilemapVersion = 2;
constexpr float kGradosARadianes = 3.14159265358979323846f / 180.0f;

vec3 transformarPuntoCapa(const CapaTilemap& c, float lx, float ly) {
    const float sx = lx * c.escala[0];
    const float sy = ly * c.escala[1];
    const float rad = c.rotacionZ * kGradosARadianes;
    const float cs = std::cos(rad);
    const float sn = std::sin(rad);
    return vec3(c.posicion[0] + sx * cs - sy * sn,
                c.posicion[1] + sx * sn + sy * cs,
                c.posicion[2]);
}

// Cotas defensivas del deserializador: acotan memoria y desalineaciones.
const std::uint32_t kMaxCapas = 256;
const int kMaxLadoGrilla = 4096;
const std::size_t kMaxNombreCapa = 256;
const std::size_t kMaxRutaTileset = 4096;

void escribirCadena(std::ofstream* file, const std::string& texto) {
    const std::uint32_t len = static_cast<std::uint32_t>(texto.size());
    file->write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) file->write(texto.data(), static_cast<std::streamsize>(len));
}

// Lee una cadena acotada; si supera la cota la salta entera para no desalinear.
void leerCadena(std::ifstream* file, std::string& texto, std::size_t cota) {
    std::uint32_t len = 0;
    file->read(reinterpret_cast<char*>(&len), sizeof(len));
    if (len > cota) {
        file->seekg(static_cast<std::streamoff>(len), std::ios::cur);
        texto.clear();
        return;
    }
    texto.assign(len, '\0');
    if (len > 0) file->read(texto.data(), static_cast<std::streamsize>(len));
}
std::atomic<std::uint64_t> gSiguienteInstanciaTilemap{1};

void sincronizarTransformDesdeCapa(CapaTilemap& c) {
    if (!c.transform) {
        c.transform = std::make_unique<Transform>();
        c.transform->gizmoHabilitado = false;
    }
    c.transform->setTranslatef(c.posicion[0], c.posicion[1], c.posicion[2]);
    c.transform->setRotatef(c.rotacionZ, 0.0f, 0.0f, 1.0f);
    c.transform->setScalef(c.escala[0], c.escala[1], 1.0f);
}

} // namespace

Tilemap::Tilemap()
    : instanciaId_(gSiguienteInstanciaTilemap.fetch_add(
          1, std::memory_order_relaxed)) {}

void Tilemap::setRutaTileset(const std::string& ruta) {
    rutaTileset_ = ruta;
    recargarTileset();
}

void Tilemap::recargarTileset() {
    const bool teniaTileset = tileset_.esValido();
    tileset_ = Tileset{};
    ultimoError_.clear();
    if (rutaTileset_.empty()) {
        if (teniaTileset) ++revision_;
        return;
    }
    if (!cargarTilesetDesdeJson(
            EditorConfig::absolutizarRuta(rutaTileset_), tileset_,
            ultimoError_)) {
        tileset_ = Tileset{};
    }
    ++revision_;
}

std::string Tilemap::rutaImagenTileset() const {
    if (rutaTileset_.empty()) return std::string();
    return tileset_.rutaImagenAbsoluta(
        EditorConfig::absolutizarRuta(rutaTileset_));
}

const CapaTilemap* Tilemap::capa(int indice) const {
    if (indice < 0 || indice >= cantidadCapas()) return nullptr;
    return &capas_[static_cast<std::size_t>(indice)];
}

CapaTilemap* Tilemap::capa(int indice) {
    if (indice < 0 || indice >= cantidadCapas()) return nullptr;
    return &capas_[static_cast<std::size_t>(indice)];
}

int Tilemap::agregarCapa(const std::string& nombre, int ancho, int alto,
                         bool colision) {
    if (ancho <= 0 || alto <= 0 || ancho > kMaxLadoGrilla ||
        alto > kMaxLadoGrilla)
        return -1;
    if (capas_.size() >= kMaxCapas) return -1;

    CapaTilemap nueva;
    nueva.nombre = nombre.empty() ? "Capa" : nombre;
    nueva.visible = true;
    nueva.colision = colision;
    nueva.ancho = ancho;
    nueva.alto = alto;
    nueva.tiles.assign(static_cast<std::size_t>(ancho) *
                           static_cast<std::size_t>(alto),
                       0);
    sincronizarTransformDesdeCapa(nueva);
    capas_.push_back(std::move(nueva));
    ++revision_;
    return cantidadCapas() - 1;
}

bool Tilemap::eliminarCapa(int indice) {
    if (indice < 0 || indice >= cantidadCapas()) return false;
    capas_.erase(capas_.begin() + indice);
    ++revision_;
    return true;
}

bool Tilemap::moverCapa(int indice, int nuevoIndice) {
    const int total = cantidadCapas();
    if (indice < 0 || indice >= total || nuevoIndice < 0 || nuevoIndice >= total ||
        indice == nuevoIndice)
        return false;
    CapaTilemap movida = std::move(capas_[static_cast<std::size_t>(indice)]);
    capas_.erase(capas_.begin() + indice);
    capas_.insert(capas_.begin() + nuevoIndice, std::move(movida));
    ++revision_;
    return true;
}

std::string Tilemap::generarNombreCapaUnico(const std::string& base) const {
    const std::string raiz = base.empty() ? "Capa" : base;
    auto enUso = [this](const std::string& candidato) {
        for (const CapaTilemap& c : capas_) {
            if (c.nombre == candidato) return true;
        }
        return false;
    };
    for (int n = 1; n <= static_cast<int>(kMaxCapas) + 1; ++n) {
        const std::string candidato = raiz + " " + std::to_string(n);
        if (!enUso(candidato)) return candidato;
    }
    return raiz;
}

void Tilemap::setCapaVisible(int indice, bool visible) {
    CapaTilemap* c = capa(indice);
    if (!c || c->visible == visible) return;
    c->visible = visible;
    ++revision_;
}

void Tilemap::setCapaColision(int indice, bool colision) {
    CapaTilemap* c = capa(indice);
    if (!c || c->colision == colision) return;
    c->colision = colision;
    ++revision_;
}

void Tilemap::setCapaNombre(int indice, const std::string& nombre) {
    CapaTilemap* c = capa(indice);
    if (!c) return;
    c->nombre = nombre.empty() ? "Capa" : nombre;
}

void Tilemap::setCapaPosicion(int indice, float x, float y, float z) {
    CapaTilemap* c = capa(indice);
    if (!c) return;
    if (c->posicion[0] == x && c->posicion[1] == y && c->posicion[2] == z) return;
    c->posicion[0] = x;
    c->posicion[1] = y;
    c->posicion[2] = z;
    if (c->transform) c->transform->setTranslatef(x, y, z);
    ++revision_;
}

void Tilemap::setCapaRotacionZ(int indice, float grados) {
    CapaTilemap* c = capa(indice);
    if (!c || c->rotacionZ == grados) return;
    c->rotacionZ = grados;
    if (c->transform) c->transform->setRotatef(grados, 0.0f, 0.0f, 1.0f);
    ++revision_;
}

void Tilemap::setCapaEscala(int indice, float sx, float sy) {
    CapaTilemap* c = capa(indice);
    if (!c) return;
    if (std::fabs(sx) < 1e-4f) sx = (sx < 0.0f) ? -1e-4f : 1e-4f;
    if (std::fabs(sy) < 1e-4f) sy = (sy < 0.0f) ? -1e-4f : 1e-4f;
    if (c->escala[0] == sx && c->escala[1] == sy) return;
    c->escala[0] = sx;
    c->escala[1] = sy;
    if (c->transform) c->transform->setScalef(sx, sy, 1.0f);
    ++revision_;
}

Transform* Tilemap::transformDeCapa(int indice) {
    CapaTilemap* c = capa(indice);
    if (!c) return nullptr;
    if (!c->transform) sincronizarTransformDesdeCapa(*c);
    return c->transform.get();
}

void Tilemap::sincronizarDesdeTransformCapa(int indice) {
    CapaTilemap* c = capa(indice);
    if (!c || !c->transform) return;
    const float* pos = c->transform->getTranslatef();
    const float* rot = c->transform->getRotatef();
    const float* esc = c->transform->getScalef();

    float angZ = rot[0];
    if (std::fabs(rot[3]) > 1e-4f) {
        if (rot[3] < 0.0f) angZ = -angZ;
    } else if (std::fabs(rot[1]) > 1e-4f || std::fabs(rot[2]) > 1e-4f) {
        angZ = c->rotacionZ;
    }
    if (!std::isfinite(angZ)) angZ = 0.0f;

    const float px = std::isfinite(pos[0]) ? pos[0] : c->posicion[0];
    const float py = std::isfinite(pos[1]) ? pos[1] : c->posicion[1];
    const float pz = std::isfinite(pos[2]) ? pos[2] : c->posicion[2];
    const float sx = std::isfinite(esc[0]) ? esc[0] : c->escala[0];
    const float sy = std::isfinite(esc[1]) ? esc[1] : c->escala[1];

    setCapaPosicion(indice, px, py, pz);
    setCapaRotacionZ(indice, angZ);
    setCapaEscala(indice, sx, sy);
    c->transform->setRotatef(c->rotacionZ, 0.0f, 0.0f, 1.0f);
    c->transform->setScalef(c->escala[0], c->escala[1], 1.0f);
}

int Tilemap::capaConGizmoActivo() const {
    for (int i = 0; i < cantidadCapas(); ++i) {
        const CapaTilemap& c = capas_[static_cast<std::size_t>(i)];
        if (c.transform && c.transform->gizmoHabilitado) return i;
    }
    return -1;
}

void Tilemap::setGizmoCapa(int indice, bool activo) {
    CapaTilemap* objetivo = capa(indice);
    if (!objetivo) return;
    if (activo) {
        for (int i = 0; i < cantidadCapas(); ++i) {
            if (i != indice && capas_[static_cast<std::size_t>(i)].transform) {
                capas_[static_cast<std::size_t>(i)].transform->gizmoHabilitado = false;
            }
        }
    }
    if (!objetivo->transform) sincronizarTransformDesdeCapa(*objetivo);
    objetivo->transform->gizmoHabilitado = activo;
}

void Tilemap::matrizLocalCapa(int indice, float out[16]) const {
    if (!out) return;
    for (int i = 0; i < 16; ++i) out[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    const CapaTilemap* c = capa(indice);
    if (!c) return;
    const float rad = c->rotacionZ * kGradosARadianes;
    const float cs = std::cos(rad);
    const float sn = std::sin(rad);
    // Column-major: T(posicion) * Rz(rotacionZ) * S(sx, sy, 1)
    out[0] = cs * c->escala[0];
    out[1] = sn * c->escala[0];
    out[4] = -sn * c->escala[1];
    out[5] = cs * c->escala[1];
    out[10] = 1.0f;
    out[12] = c->posicion[0];
    out[13] = c->posicion[1];
    out[14] = c->posicion[2];
}

void Tilemap::pintar(int indice, int x, int y, std::uint32_t id) {
    CapaTilemap* c = capa(indice);
    if (!c) return;
    if (x < 0 || y < 0 || x >= c->ancho || y >= c->alto) return;
    std::uint32_t& celda =
        c->tiles[static_cast<std::size_t>(y) * c->ancho + x];
    if (celda == id) return;
    celda = id;
    ++revision_;
}

std::uint32_t Tilemap::tileEn(int indice, int x, int y) const {
    const CapaTilemap* c = capa(indice);
    if (!c) return 0;
    if (x < 0 || y < 0 || x >= c->ancho || y >= c->alto) return 0;
    return c->tiles[static_cast<std::size_t>(y) * c->ancho + x];
}

ColisionTile Tilemap::colisionDeTile(std::uint32_t id) const {
    return tileset_.colisionDe(id);
}

bool Tilemap::fijarColisionTile(std::uint32_t id, const ColisionTile& colision,
                                bool guardarEnDisco) {
    if (!tileset_.esValido() || id == 0 ||
        id > static_cast<std::uint32_t>(tileset_.tileCount))
        return false;
    tileset_.fijarColision(id, colision);
    ++revision_;
    if (guardarEnDisco && !rutaTileset_.empty()) {
        return guardarTilesetAJson(EditorConfig::absolutizarRuta(rutaTileset_),
                                   tileset_, ultimoError_);
    }
    return true;
}

bool Tilemap::construirGeometria(Mesh& out) const {
    out = Mesh{};
    if (!tileset_.esValido()) return false;

    bool hayTiles = false;
    for (const CapaTilemap& c : capas_) {
        if (!c.visible) continue;

        for (int y = 0; y < c.alto; ++y) {
            for (int x = 0; x < c.ancho; ++x) {
                const std::uint32_t id =
                    c.tiles[static_cast<std::size_t>(y) * c.ancho + x];
                if (id == 0) continue;

                float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
                tileset_.uvDeTile(id, uv);

                // 1 tile = 1 unidad local; la fila 0 va arriba (eje Y hacia
                // arriba), por eso el centro en Y es negativo.
                const float cx = static_cast<float>(x) + 0.5f;
                const float cy = -(static_cast<float>(y) + 0.5f);

                const unsigned int base =
                    static_cast<unsigned int>(out.vertices.size());
                out.vertices.push_back(transformarPuntoCapa(c, cx - 0.5f, cy - 0.5f));
                out.vertices.push_back(transformarPuntoCapa(c, cx + 0.5f, cy - 0.5f));
                out.vertices.push_back(transformarPuntoCapa(c, cx + 0.5f, cy + 0.5f));
                out.vertices.push_back(transformarPuntoCapa(c, cx - 0.5f, cy + 0.5f));
                out.uvs.push_back(vec2(uv[0], uv[1]));
                out.uvs.push_back(vec2(uv[2], uv[1]));
                out.uvs.push_back(vec2(uv[2], uv[3]));
                out.uvs.push_back(vec2(uv[0], uv[3]));
                out.indices.push_back(base + 0);
                out.indices.push_back(base + 1);
                out.indices.push_back(base + 2);
                out.indices.push_back(base + 0);
                out.indices.push_back(base + 2);
                out.indices.push_back(base + 3);
                // El tilemap no requiere iluminacion; una normal +Z mantiene el
                // formato de vertice valido si el shader la consulta.
                out.normals.push_back(vec3(0.0f, 0.0f, 1.0f));
                out.normals.push_back(vec3(0.0f, 0.0f, 1.0f));
                out.normals.push_back(vec3(0.0f, 0.0f, 1.0f));
                out.normals.push_back(vec3(0.0f, 0.0f, 1.0f));
            }
        }
    }
    return !out.vertices.empty();
}

const Mesh& Tilemap::mallaHorneada() const {
    if (!mallaConstruida_ || mallaRevision_ != revision_) {
        construirGeometria(mallaCache_);
        mallaRevision_ = revision_;
        mallaConstruida_ = true;
    }
    return mallaCache_;
}

void Tilemap::onLoaded(GameObject& /*dueno*/) { recargarTileset(); }

void Tilemap::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(kTilemapMagic, sizeof(kTilemapMagic));
    file->write(reinterpret_cast<const char*>(&kTilemapVersion),
                sizeof(kTilemapVersion));

    const std::string relativa = EditorConfig::relativizarRuta(rutaTileset_);
    escribirCadena(file, relativa);

    const std::uint32_t total = static_cast<std::uint32_t>(capas_.size());
    file->write(reinterpret_cast<const char*>(&total), sizeof(total));
    for (const CapaTilemap& c : capas_) {
        escribirCadena(file, c.nombre);
        const std::uint8_t flags =
            static_cast<std::uint8_t>((c.visible ? 0x1 : 0x0) |
                                      (c.colision ? 0x2 : 0x0));
        file->write(reinterpret_cast<const char*>(&flags), sizeof(flags));
        const std::int32_t ancho = c.ancho;
        const std::int32_t alto = c.alto;
        file->write(reinterpret_cast<const char*>(&ancho), sizeof(ancho));
        file->write(reinterpret_cast<const char*>(&alto), sizeof(alto));
        file->write(reinterpret_cast<const char*>(c.posicion), sizeof(c.posicion));
        file->write(reinterpret_cast<const char*>(&c.rotacionZ), sizeof(c.rotacionZ));
        file->write(reinterpret_cast<const char*>(c.escala), sizeof(c.escala));
        if (!c.tiles.empty())
            file->write(reinterpret_cast<const char*>(c.tiles.data()),
                        static_cast<std::streamsize>(c.tiles.size() *
                                                     sizeof(std::uint32_t)));
    }
}

void Tilemap::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;

    char magic[4] = {};
    file->read(magic, sizeof(magic));
    if (!(file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
          std::memcmp(magic, kTilemapMagic, sizeof(magic)) == 0)) {
        file->seekg(-static_cast<std::streamoff>(sizeof(magic)), std::ios::cur);
        return;
    }

    std::uint32_t version = 0;
    file->read(reinterpret_cast<char*>(&version), sizeof(version));
    if (version != 1 && version != kTilemapVersion) return;

    std::string relativa;
    leerCadena(file, relativa, kMaxRutaTileset);
    rutaTileset_ = EditorConfig::absolutizarRuta(relativa);

    capas_.clear();
    std::uint32_t total = 0;
    file->read(reinterpret_cast<char*>(&total), sizeof(total));
    total = std::min(total, kMaxCapas);

    for (std::uint32_t i = 0; i < total; ++i) {
        CapaTilemap c;
        leerCadena(file, c.nombre, kMaxNombreCapa);
        std::uint8_t flags = 0;
        file->read(reinterpret_cast<char*>(&flags), sizeof(flags));
        c.visible = (flags & 0x1) != 0;
        c.colision = (flags & 0x2) != 0;

        std::int32_t ancho = 0;
        std::int32_t alto = 0;
        file->read(reinterpret_cast<char*>(&ancho), sizeof(ancho));
        file->read(reinterpret_cast<char*>(&alto), sizeof(alto));
        ancho = std::clamp(ancho, 0, kMaxLadoGrilla);
        alto = std::clamp(alto, 0, kMaxLadoGrilla);
        c.ancho = ancho;
        c.alto = alto;
        if (version >= 2) {
            file->read(reinterpret_cast<char*>(c.posicion), sizeof(c.posicion));
            file->read(reinterpret_cast<char*>(&c.rotacionZ), sizeof(c.rotacionZ));
            file->read(reinterpret_cast<char*>(c.escala), sizeof(c.escala));
            if (std::fabs(c.escala[0]) < 1e-4f) c.escala[0] = 1.0f;
            if (std::fabs(c.escala[1]) < 1e-4f) c.escala[1] = 1.0f;
        }

        const std::size_t celdas = static_cast<std::size_t>(ancho) *
                                   static_cast<std::size_t>(alto);
        c.tiles.assign(celdas, 0);
        if (celdas > 0)
            file->read(reinterpret_cast<char*>(c.tiles.data()),
                       static_cast<std::streamsize>(celdas *
                                                    sizeof(std::uint32_t)));
        sincronizarTransformDesdeCapa(c);
        capas_.push_back(std::move(c));
    }

    tileset_ = Tileset{};
    ++revision_;
}

