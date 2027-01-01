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
// Transforms derivados y estado activo en la jerarquia: la consulta en vivo de
// estaActivoEnJerarquia, el transform global de un collider (compuesto con el
// del dueno, con el del padre o copiado del local) y el transform global de un
// objeto con o sin SocketHueso, a traves de todas las altas y bajas de
// componentes.
#include "SceneSerializationTestsDetalle.h"

#include <cstring>

#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h"

namespace {

// Compara dos transforms bit a bit (posicion, rotacion, escala y banderas).
bool mismosBits(Transform a, Transform b) {
    return std::memcmp(a.getTranslatef(), b.getTranslatef(), 3 * sizeof(float)) == 0 &&
           std::memcmp(a.getRotatef(), b.getRotatef(), 4 * sizeof(float)) == 0 &&
           std::memcmp(a.getScalef(), b.getScalef(), 3 * sizeof(float)) == 0 &&
           a.childsFreeze == b.childsFreeze && a.gizmoHabilitado == b.gizmoHabilitado;
}

// global = padre x local, descompuesto sobre un Transform nuevo.
Transform composicionDeReferencia(Transform* padre, Transform* local) {
    float padreMat[16], localMat[16], globalMat[16];
    buildMatrixFromTransform(padre, padreMat);
    buildMatrixFromTransform(local, localMat);
    const glm::mat4 global = glm::make_mat4(padreMat) * glm::make_mat4(localMat);
    const float* ptr = glm::value_ptr(global);
    for (int i = 0; i < 16; ++i) globalMat[i] = ptr[i];
    Transform resultado;
    decomposeMatrixToTransform(globalMat, &resultado);
    return resultado;
}

// global = padre x hueso x local, descompuesto sobre un Transform nuevo.
Transform composicionConHueso(Transform* padre, const glm::mat4& hueso, Transform* local) {
    float padreMat[16], localMat[16], globalMat[16];
    buildMatrixFromTransform(padre, padreMat);
    buildMatrixFromTransform(local, localMat);
    const glm::mat4 global = glm::make_mat4(padreMat) * hueso * glm::make_mat4(localMat);
    const float* ptr = glm::value_ptr(global);
    for (int i = 0; i < 16; ++i) globalMat[i] = ptr[i];
    Transform resultado;
    decomposeMatrixToTransform(globalMat, &resultado);
    return resultado;
}

void activoEnJerarquiaEnVivo() {
    GameObject raiz;
    GameObject medio;
    GameObject hoja;
    medio.setParentEntity(&raiz);
    hoja.setParentEntity(&medio);
    CHECK(raiz.estaActivoEnJerarquia() && medio.estaActivoEnJerarquia() &&
              hoja.estaActivoEnJerarquia(),
          "una cadena con todo activo esta activa en la jerarquia");

    raiz.setState(false);
    CHECK(!raiz.estaActivoEnJerarquia() && !medio.estaActivoEnJerarquia() &&
              !hoja.estaActivoEnJerarquia(),
          "desactivar la raiz apaga toda la cadena en la misma consulta");
    raiz.setState(true);
    medio.setState(false);
    CHECK(raiz.estaActivoEnJerarquia() && !medio.estaActivoEnJerarquia() &&
              !hoja.estaActivoEnJerarquia() && hoja.getState(),
          "desactivar un intermedio apaga a sus descendientes sin tocar su estado");

    hoja.setParentEntity(&raiz);
    CHECK(hoja.estaActivoEnJerarquia(),
          "al reubicar la hoja bajo un ancestro activo vuelve a estar activa");
    hoja.setParentEntity(&medio);
    CHECK(!hoja.estaActivoEnJerarquia(), "al volver bajo el intermedio apagado se apaga");
    medio.setState(true);
    hoja.setState(false);
    CHECK(medio.estaActivoEnJerarquia() && !hoja.estaActivoEnJerarquia(),
          "un objeto apagado no esta activo aunque sus ancestros lo esten");
    hoja.setState(true);
    hoja.setParentEntity(nullptr);
    medio.setState(false);
    CHECK(hoja.estaActivoEnJerarquia(), "un objeto sin padre depende solo de su estado");

    // La subida se corta a los 256 niveles: un ancestro apagado mas arriba no
    // cuenta.
    std::vector<std::unique_ptr<GameObject>> cadena;
    for (int i = 0; i < 300; ++i) {
        cadena.push_back(std::make_unique<GameObject>());
        if (i > 0) cadena[i]->setParentEntity(cadena[i - 1].get());
    }
    cadena[299 - 200]->setState(false);
    CHECK(!cadena.back()->estaActivoEnJerarquia(),
          "un ancestro apagado a 200 niveles apaga al descendiente");
    cadena[299 - 200]->setState(true);
    cadena[0]->setState(false);
    CHECK(cadena.back()->estaActivoEnJerarquia() && !cadena[200]->estaActivoEnJerarquia(),
          "la subida de estaActivoEnJerarquia se corta a los 256 niveles");
    for (int i = 299; i > 0; --i) cadena[i]->setParentEntity(nullptr);
}

void transformGlobalDelCollider() {
    // Camino con dueno: global = dueno->getGlobalTransform() x local.
    GameObject abuelo;
    GameObject dueno;
    dueno.setParentEntity(&abuelo);
    abuelo.getComponent<Transform>()->setTranslatef(1.0f, 2.0f, 3.0f);
    abuelo.getComponent<Transform>()->setRotatef(30.0f, 0.0f, 1.0f, 0.0f);
    abuelo.getComponent<Transform>()->setScalef(2.0f, 2.0f, 2.0f);
    dueno.getComponent<Transform>()->setTranslatef(0.5f, 0.0f, -1.0f);
    dueno.getComponent<Transform>()->setRotatef(45.0f, 1.0f, 0.0f, 0.0f);
    auto nuevo = std::make_unique<EsfereCollider>(1.0f, dueno.getComponent<Transform>(), &dueno);
    EsfereCollider* col = nuevo.get();
    dueno.addComponent(std::move(nuevo));
    col->getTransform()->setTranslatef(0.0f, 1.0f, 0.25f);
    col->getTransform()->setScalef(1.5f, 1.0f, 1.0f);

    auto esperadoConDueno = [&]() {
        return composicionDeReferencia(dueno.getGlobalTransform(), col->getTransform());
    };
    Transform primero = col->getGlobalTransform();
    Transform esperado = esperadoConDueno();
    CHECK(mismosBits(primero, esperado),
          "el collider compone el global del dueno con su local, al bit");
    CHECK(primero.gizmoHabilitado && !primero.childsFreeze,
          "el global del collider es un Transform nuevo (banderas por defecto)");
    bool repetidoIgual = true;
    for (int i = 0; i < 5; ++i) {
        Transform otra = col->getGlobalTransform();
        repetidoIgual = repetidoIgual && mismosBits(otra, primero);
    }
    CHECK(repetidoIgual, "consultas repetidas sin cambios devuelven el mismo global al bit");

    col->getTransform()->setTranslatef(0.0f, 2.0f, 0.25f);
    Transform trasLocal = col->getGlobalTransform();
    esperado = esperadoConDueno();
    CHECK(mismosBits(trasLocal, esperado) && !mismosBits(trasLocal, primero),
          "un cambio en el local del collider se refleja en la consulta siguiente");

    dueno.getComponent<Transform>()->setTranslatef(0.5f, 3.0f, -1.0f);
    Transform trasDueno = col->getGlobalTransform();
    esperado = esperadoConDueno();
    CHECK(mismosBits(trasDueno, esperado) && !mismosBits(trasDueno, trasLocal),
          "un cambio en el Transform del dueno se refleja en la consulta siguiente");

    abuelo.getComponent<Transform>()->setRotatef(60.0f, 0.0f, 1.0f, 0.0f);
    Transform trasAbuelo = col->getGlobalTransform();
    esperado = esperadoConDueno();
    CHECK(mismosBits(trasAbuelo, esperado) && !mismosBits(trasAbuelo, trasDueno),
          "un cambio en un ancestro del dueno se refleja en la consulta siguiente");

    // Escritura de un solo eje por el setter (gizmo, scripts).
    col->getTransform()->setTranslatef(-4.0f, 2.0f, 0.25f);
    Transform trasEje = col->getGlobalTransform();
    esperado = esperadoConDueno();
    CHECK(mismosBits(trasEje, esperado) && !mismosBits(trasEje, trasAbuelo),
          "un cambio de un solo eje por el setter se refleja en la consulta siguiente");

    // Volver a un estado anterior da el mismo resultado que tuvo entonces.
    col->getTransform()->setTranslatef(0.0f, 2.0f, 0.25f);
    Transform deVuelta = col->getGlobalTransform();
    CHECK(mismosBits(deVuelta, trasAbuelo), "volver a un estado anterior da su mismo global");

    // Dos colliders en objetos distintos no comparten resultado.
    GameObject otroDueno;
    auto otroNuevo =
        std::make_unique<EsfereCollider>(1.0f, otroDueno.getComponent<Transform>(), &otroDueno);
    EsfereCollider* otro = otroNuevo.get();
    otroDueno.addComponent(std::move(otroNuevo));
    otroDueno.getComponent<Transform>()->setTranslatef(9.0f, 0.0f, 0.0f);
    Transform globalOtro = otro->getGlobalTransform();
    CHECK(globalOtro.getTranslatef()[0] == 9.0f && !mismosBits(globalOtro, deVuelta),
          "cada collider calcula su propio global");
    CHECK(mismosBits(col->getGlobalTransform(), deVuelta),
          "consultar otro collider no altera el global del primero");

    // Camino sin dueno: global = transform del padre x local.
    Transform padreSuelto;
    padreSuelto.setTranslatef(-2.0f, 0.0f, 5.0f);
    padreSuelto.setRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    EsfereCollider suelto(1.0f, &padreSuelto, nullptr);
    suelto.getTransform()->setTranslatef(1.0f, 0.0f, 0.0f);
    Transform globalSuelto = suelto.getGlobalTransform();
    esperado = composicionDeReferencia(&padreSuelto, suelto.getTransform());
    CHECK(mismosBits(globalSuelto, esperado),
          "sin dueno el collider compone el transform del padre con su local");
    padreSuelto.setTranslatef(-2.0f, 1.0f, 5.0f);
    Transform trasPadreSuelto = suelto.getGlobalTransform();
    esperado = composicionDeReferencia(&padreSuelto, suelto.getTransform());
    CHECK(mismosBits(trasPadreSuelto, esperado) && !mismosBits(trasPadreSuelto, globalSuelto),
          "sin dueno un cambio en el padre se refleja en la consulta siguiente");

    // Matriz no finita: la descomposicion se aborta y queda el Transform nuevo
    // por defecto, no el resultado de una consulta anterior.
    padreSuelto.setTranslatef(-2.0f, std::numeric_limits<float>::quiet_NaN(), 5.0f);
    Transform conNaN = suelto.getGlobalTransform();
    Transform porDefecto;
    CHECK(mismosBits(conNaN, porDefecto),
          "con un padre no finito el global es un Transform por defecto");
    Transform conNaNOtraVez = suelto.getGlobalTransform();
    CHECK(mismosBits(conNaNOtraVez, porDefecto),
          "la consulta repetida con un padre no finito sigue siendo el valor por defecto");
    padreSuelto.setTranslatef(-2.0f, 1.0f, 5.0f);
    Transform recuperado = suelto.getGlobalTransform();
    CHECK(mismosBits(recuperado, trasPadreSuelto),
          "al volver a valores finitos se recupera el global correcto");

    // Escala cero: caso degenerado de la descomposicion.
    padreSuelto.setScalef(0.0f, 1.0f, 1.0f);
    Transform aplanado = suelto.getGlobalTransform();
    esperado = composicionDeReferencia(&padreSuelto, suelto.getTransform());
    CHECK(mismosBits(aplanado, esperado) && aplanado.getScalef()[0] == 0.0f,
          "con escala cero el global del collider queda aplanado y finito");
    padreSuelto.setScalef(1.0f, 1.0f, 1.0f);

    // Sin dueno ni padre: copia del local.
    EsfereCollider aislado(1.0f, nullptr, nullptr);
    aislado.getTransform()->setTranslatef(3.0f, 4.0f, 5.0f);
    aislado.getTransform()->setRotatef(10.0f, 0.0f, 1.0f, 0.0f);
    Transform copia = aislado.getGlobalTransform();
    CHECK(copia.getTranslatef()[0] == 3.0f && copia.getTranslatef()[2] == 5.0f &&
              copia.getRotatef()[0] == 10.0f && copia.getScalef()[0] == 1.0f,
          "sin dueno ni padre el global es la copia del local");
    aislado.getTransform()->setTranslatef(6.0f, 4.0f, 5.0f);
    CHECK(aislado.getGlobalTransform().getTranslatef()[0] == 6.0f,
          "sin dueno ni padre un cambio en el local se refleja en la consulta siguiente");
}

void transformGlobalConYSinSocket() {
    GameObject personaje;
    personaje.getComponent<Transform>()->setTranslatef(4.0f, 0.0f, 2.0f);
    personaje.getComponent<Transform>()->setRotatef(20.0f, 0.0f, 1.0f, 0.0f);
    auto anim = std::make_unique<AnimadorEsqueletico>();
    AnimadorEsqueletico* pAnim = anim.get();
    personaje.addComponent(std::move(anim));
    DatosEsqueleto esq;
    Hueso h;
    h.nombre = "mano_der";
    h.offsetMatrix = glm::mat4(1.0f);
    esq.huesos.push_back(h);
    esq.mapaHuesos["mano_der"] = 0;
    NodoEsqueleto nodo;
    nodo.nombre = "mano_der";
    nodo.indicePadre = -1;
    nodo.indiceHueso = 0;
    nodo.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.5f, 1.4f, -0.3f));
    esq.nodos.push_back(nodo);
    pAnim->evaluar(esq, 0.0f);
    glm::mat4 hueso(1.0f);
    CHECK(pAnim->obtenerMatrizHueso("mano_der", hueso), "el animador expone la matriz del hueso");

    GameObject arma;
    arma.setParentEntity(&personaje);
    arma.getComponent<Transform>()->setTranslatef(0.0f, 0.1f, 0.0f);
    Transform* local = arma.getComponent<Transform>();
    Transform* padre = personaje.getGlobalTransform();

    Transform sinSocket = composicionDeReferencia(padre, local);
    Transform conSocket = composicionConHueso(padre, hueso, local);
    CHECK(mismosBits(*arma.getGlobalTransform(), sinSocket),
          "sin SocketHueso el global compone padre y local");

    // Alta del socket despues de haber consultado (la cache previa no vale).
    auto socket = std::make_unique<SocketHueso>();
    socket->setNombreHueso("mano_der");
    SocketHueso* pSocket = socket.get();
    arma.addComponent(std::move(socket));
    CHECK(mismosBits(*arma.getGlobalTransform(), conSocket),
          "al agregar un SocketHueso el global pasa por el hueso");
    CHECK(mismosBits(*arma.getGlobalTransform(), conSocket),
          "con SocketHueso la consulta repetida da el mismo global");

    pSocket->setActivo(false);
    CHECK(mismosBits(*arma.getGlobalTransform(), sinSocket),
          "un SocketHueso inactivo no aplica el hueso");
    pSocket->setActivo(true);
    pSocket->setNombreHueso("");
    CHECK(mismosBits(*arma.getGlobalTransform(), sinSocket),
          "un SocketHueso sin hueso no aplica el hueso");
    pSocket->setNombreHueso("mano_der");
    CHECK(mismosBits(*arma.getGlobalTransform(), conSocket),
          "al reactivar el SocketHueso vuelve a aplicar el hueso");

    // Baja por extraccion y alta de nuevo.
    std::unique_ptr<Component> extraido = arma.extractComponent(pSocket);
    CHECK(extraido != nullptr && mismosBits(*arma.getGlobalTransform(), sinSocket),
          "al extraer el SocketHueso el global deja de pasar por el hueso");
    arma.addComponent(std::move(extraido));
    CHECK(mismosBits(*arma.getGlobalTransform(), conSocket),
          "al devolver el SocketHueso extraido vuelve a pasar por el hueso");

    // Un segundo SocketHueso se rechaza (unico por objeto) y no cambia nada.
    auto segundo = std::make_unique<SocketHueso>();
    arma.addComponent(std::move(segundo));
    int sockets = 0;
    for (auto* p = arma.getComponents()->first(); p;
         p = (p != arma.getComponents()->last()) ? arma.getComponents()->next(p) : nullptr) {
        if (dynamic_cast<SocketHueso*>(p->getElement())) ++sockets;
    }
    CHECK(sockets == 1, "un objeto admite un solo SocketHueso");

    // Baja por borrado.
    arma.deleteComponent(arma.getComponent<SocketHueso>());
    CHECK(arma.getComponent<SocketHueso>() == nullptr &&
              mismosBits(*arma.getGlobalTransform(), sinSocket),
          "al borrar el SocketHueso el global deja de pasar por el hueso");

    // Sin padre el SocketHueso no tiene efecto.
    GameObject suelto;
    suelto.getComponent<Transform>()->setTranslatef(1.0f, 2.0f, 3.0f);
    auto socketSuelto = std::make_unique<SocketHueso>();
    socketSuelto->setNombreHueso("mano_der");
    suelto.addComponent(std::move(socketSuelto));
    CHECK(suelto.getGlobalTransform() == suelto.getComponent<Transform>(),
          "sin padre el global es el Transform local aunque haya SocketHueso");

    // Guardado y carga: la lectura reemplaza la lista de componentes.
    TempPruebas::CarpetaPrueba carpeta("funshi_socket_hueso");
    GameObject conSocketEnDisco;
    conSocketEnDisco.setId(9301);
    conSocketEnDisco.getComponent<Transform>()->setTranslatef(0.0f, 0.1f, 0.0f);
    auto socketDisco = std::make_unique<SocketHueso>();
    socketDisco->setNombreHueso("mano_der");
    conSocketEnDisco.addComponent(std::move(socketDisco));
    CHECK(conSocketEnDisco.saveEntity(carpeta.ruta().string()),
          "se guarda un objeto con SocketHueso");
    GameObject sinSocketEnDisco;
    sinSocketEnDisco.setId(9302);
    sinSocketEnDisco.getComponent<Transform>()->setTranslatef(0.0f, 0.1f, 0.0f);
    CHECK(sinSocketEnDisco.saveEntity(carpeta.ruta().string()),
          "se guarda un objeto sin SocketHueso");

    GameObject lector;
    lector.setParentEntity(&personaje);
    lector.setId(9301);
    CHECK(lector.loadEntity(carpeta.ruta().string()) &&
              lector.getComponent<SocketHueso>() != nullptr,
          "la carga trae el SocketHueso");
    CHECK(mismosBits(*lector.getGlobalTransform(), conSocket),
          "tras cargar un SocketHueso el global pasa por el hueso");
    lector.setId(9302);
    CHECK(lector.loadEntity(carpeta.ruta().string()) &&
              lector.getComponent<SocketHueso>() == nullptr,
          "la carga de un objeto sin SocketHueso lo quita");
    CHECK(mismosBits(*lector.getGlobalTransform(), sinSocket),
          "tras cargar sin SocketHueso el global deja de pasar por el hueso");
    lector.setParentEntity(nullptr);
    arma.setParentEntity(nullptr);
}

}  // namespace

void transformsDerivadosYActivoEnJerarquia() {
    activoEnJerarquiaEnVivo();
    transformGlobalDelCollider();
    transformGlobalConYSinSocket();
}
