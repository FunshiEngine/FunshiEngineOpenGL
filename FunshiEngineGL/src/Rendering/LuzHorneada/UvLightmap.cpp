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
#include "UvLightmap.h"

#include <xatlas.h>

#include <algorithm>
#include <cstring>
#include <fstream>

namespace Rendering {

namespace {

constexpr char kMagia[4] = {'F', 'U', 'V', '2'};
constexpr std::uint32_t kVersion = 1;

void mezclar(std::uint64_t& h, const void* datos, std::size_t bytes) {
    const auto* p = static_cast<const unsigned char*>(datos);
    for (std::size_t i = 0; i < bytes; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
}

template <class T>
void mezclarVector(std::uint64_t& h, const std::vector<T>& v) {
    const std::uint64_t n = v.size();
    mezclar(h, &n, sizeof(n));
    if (!v.empty()) mezclar(h, v.data(), v.size() * sizeof(T));
}

template <class T>
void escribirVector(std::ofstream& out, const std::vector<T>& v) {
    const std::uint64_t n = v.size();
    out.write(reinterpret_cast<const char*>(&n), sizeof(n));
    if (n) out.write(reinterpret_cast<const char*>(v.data()), static_cast<std::streamsize>(n * sizeof(T)));
}

template <class T>
bool leerVector(std::ifstream& in, std::vector<T>& v) {
    std::uint64_t n = 0;
    if (!in.read(reinterpret_cast<char*>(&n), sizeof(n))) return false;
    if (n > (1ull << 28)) return false;
    v.resize(static_cast<std::size_t>(n));
    if (n && !in.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(n * sizeof(T))))
        return false;
    return true;
}

}  // namespace

std::uint64_t firmaMalla(const Mesh& m) {
    std::uint64_t h = 1469598103934665603ull;
    mezclarVector(h, m.vertices);
    mezclarVector(h, m.normals);
    mezclarVector(h, m.uvs);
    mezclarVector(h, m.indices);
    for (const SubMalla& s : m.subMallas) {
        mezclar(h, &s.indiceInicio, sizeof(s.indiceInicio));
        mezclar(h, &s.indiceCantidad, sizeof(s.indiceCantidad));
    }
    return h;
}

ResultadoUv2 generarUv2(const Mesh& m, const OpcionesUv2& opciones) {
    ResultadoUv2 r;
    if (m.vertices.empty() || m.indices.size() < 3 || m.indices.size() % 3 != 0 || m.hasSkinning())
        return r;
    for (unsigned int i : m.indices)
        if (i >= m.vertices.size()) return r;
    const bool conNormales = m.normals.size() == m.vertices.size();

    xatlas::Atlas* atlas = xatlas::Create();
    xatlas::MeshDecl decl;
    decl.vertexPositionData = &m.vertices[0].x;
    decl.vertexPositionStride = sizeof(m.vertices[0]);
    decl.vertexCount = static_cast<std::uint32_t>(m.vertices.size());
    if (conNormales) {
        decl.vertexNormalData = &m.normals[0].x;
        decl.vertexNormalStride = sizeof(m.normals[0]);
    }
    decl.indexData = m.indices.data();
    decl.indexCount = static_cast<std::uint32_t>(m.indices.size());
    decl.indexFormat = xatlas::IndexFormat::UInt32;
    if (xatlas::AddMesh(atlas, decl) != xatlas::AddMeshError::Success) {
        xatlas::Destroy(atlas);
        return r;
    }
    xatlas::PackOptions pack;
    pack.texelsPerUnit = std::max(0.01f, opciones.texelesPorUnidad);
    pack.padding = opciones.relleno;
    pack.bilinear = true;
    pack.blockAlign = true;
    xatlas::Generate(atlas, xatlas::ChartOptions(), pack);
    if (atlas->meshCount != 1 || atlas->width == 0 || atlas->height == 0) {
        xatlas::Destroy(atlas);
        return r;
    }
    const xatlas::Mesh& salida = atlas->meshes[0];
    if (salida.indexCount != m.indices.size()) {
        xatlas::Destroy(atlas);
        return r;
    }

    Mesh& d = r.malla;
    d.name = m.name;
    d.subMallas = m.subMallas;
    const bool conUv = m.uvs.size() == m.vertices.size();
    const bool conTangentes =
        m.tangents.size() == m.vertices.size() && m.bitangents.size() == m.vertices.size();
    const float invAncho = 1.0f / static_cast<float>(atlas->width);
    const float invAlto = 1.0f / static_cast<float>(atlas->height);
    d.vertices.reserve(salida.vertexCount);
    for (std::uint32_t i = 0; i < salida.vertexCount; ++i) {
        const xatlas::Vertex& v = salida.vertexArray[i];
        const std::uint32_t o = v.xref;
        d.vertices.push_back(m.vertices[o]);
        if (conNormales) d.normals.push_back(m.normals[o]);
        if (conUv) d.uvs.push_back(m.uvs[o]);
        if (conTangentes) {
            d.tangents.push_back(m.tangents[o]);
            d.bitangents.push_back(m.bitangents[o]);
        }
        d.uvs2.emplace_back(std::clamp(v.uv[0] * invAncho, 0.0f, 1.0f),
                            std::clamp(v.uv[1] * invAlto, 0.0f, 1.0f));
    }
    d.indices.assign(salida.indexArray, salida.indexArray + salida.indexCount);
    r.ancho = atlas->width;
    r.alto = atlas->height;
    r.firma = firmaMalla(m);
    r.ok = true;
    xatlas::Destroy(atlas);
    return r;
}

bool guardarUv2(const std::string& ruta, const ResultadoUv2& r) {
    if (!r.ok) return false;
    std::ofstream out(ruta, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(kMagia, 4);
    out.write(reinterpret_cast<const char*>(&kVersion), sizeof(kVersion));
    out.write(reinterpret_cast<const char*>(&r.firma), sizeof(r.firma));
    out.write(reinterpret_cast<const char*>(&r.ancho), sizeof(r.ancho));
    out.write(reinterpret_cast<const char*>(&r.alto), sizeof(r.alto));
    const Mesh& m = r.malla;
    escribirVector(out, m.vertices);
    escribirVector(out, m.normals);
    escribirVector(out, m.tangents);
    escribirVector(out, m.bitangents);
    escribirVector(out, m.uvs);
    escribirVector(out, m.uvs2);
    escribirVector(out, m.indices);
    const std::uint64_t regiones = m.subMallas.size();
    out.write(reinterpret_cast<const char*>(&regiones), sizeof(regiones));
    for (const SubMalla& s : m.subMallas) {
        const std::uint32_t largo = static_cast<std::uint32_t>(s.nombreMaterial.size());
        out.write(reinterpret_cast<const char*>(&largo), sizeof(largo));
        out.write(s.nombreMaterial.data(), largo);
        out.write(reinterpret_cast<const char*>(&s.indiceInicio), sizeof(s.indiceInicio));
        out.write(reinterpret_cast<const char*>(&s.indiceCantidad), sizeof(s.indiceCantidad));
    }
    return static_cast<bool>(out);
}

bool cargarUv2(const std::string& ruta, std::uint64_t firmaEsperada, ResultadoUv2& r) {
    std::ifstream in(ruta, std::ios::binary);
    if (!in) return false;
    char magia[4] = {};
    std::uint32_t version = 0;
    ResultadoUv2 leido;
    if (!in.read(magia, 4) || std::memcmp(magia, kMagia, 4) != 0) return false;
    if (!in.read(reinterpret_cast<char*>(&version), sizeof(version)) || version != kVersion)
        return false;
    if (!in.read(reinterpret_cast<char*>(&leido.firma), sizeof(leido.firma)) ||
        leido.firma != firmaEsperada)
        return false;
    in.read(reinterpret_cast<char*>(&leido.ancho), sizeof(leido.ancho));
    in.read(reinterpret_cast<char*>(&leido.alto), sizeof(leido.alto));
    Mesh& m = leido.malla;
    if (!leerVector(in, m.vertices) || !leerVector(in, m.normals) || !leerVector(in, m.tangents) ||
        !leerVector(in, m.bitangents) || !leerVector(in, m.uvs) || !leerVector(in, m.uvs2) ||
        !leerVector(in, m.indices))
        return false;
    std::uint64_t regiones = 0;
    if (!in.read(reinterpret_cast<char*>(&regiones), sizeof(regiones)) || regiones > 65536) return false;
    for (std::uint64_t i = 0; i < regiones; ++i) {
        SubMalla s;
        std::uint32_t largo = 0;
        if (!in.read(reinterpret_cast<char*>(&largo), sizeof(largo)) || largo > 4096) return false;
        s.nombreMaterial.resize(largo);
        if (largo && !in.read(&s.nombreMaterial[0], largo)) return false;
        if (!in.read(reinterpret_cast<char*>(&s.indiceInicio), sizeof(s.indiceInicio)) ||
            !in.read(reinterpret_cast<char*>(&s.indiceCantidad), sizeof(s.indiceCantidad)))
            return false;
        m.subMallas.push_back(std::move(s));
    }
    for (unsigned int i : m.indices)
        if (i >= m.vertices.size()) return false;
    if (m.uvs2.size() != m.vertices.size()) return false;
    leido.ok = true;
    r = std::move(leido);
    return true;
}

}  // namespace Rendering
