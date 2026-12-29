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
#ifndef SCRIPTGAMEOBJECT_H
#define SCRIPTGAMEOBJECT_H

#include <cstdint>

// Interfaz que ven los scripts sobre GameObject. Para que el .so/.dll de un
// script NO tenga que enlazar contra el motor (ni depender de las cabeceras que
// arrastran Bullet/Assimp), el motor inyecta una TABLA DE PUNTEROS A FUNCION:
// IScriptBehaviour::conectarApi(). Los scripts la usan via `this->api->...`.

class GameObject;

namespace MotorScript {

// Tabla de acceso a transform/nombre/log. Implementada por el motor
// (ScriptGameObject.cpp) y entregada al comportamiento en su creacion.
//
// Convencion de versionado: APPEND-ONLY. Los campos nuevos se agregan SIEMPRE
// al final y los existentes no se reordenan ni se cambian de tipo. Esto permite
// versionar la tabla; no promete compatibilidad binaria entre versiones del
// motor. Incrementar esta version cuando cambie el contrato/API/runtime: el
// cache la incorpora y recompila los scripts con el motor actualizado.
// La tabla de servicios tambien es APPEND-ONLY y comparte este numero: la
// v8 anadio las funciones de musica, asi que los scripts compilados contra
// el contrato viejo se recompilan con la cabecera nueva.
// Version semantica de la API/runtime de scripts normalizada al formato del
// motor (X.Y.Z, p.ej. v0.0.45): reduce el tamano de version y unifica formato.
constexpr int versionApiMayor = 0;
constexpr int versionApiMenor = 0;
constexpr int versionApiParche = 45;
constexpr const char* versionApiTexto = "0.0.45";
constexpr const char* versionApiEtiqueta = "v0.0.45";
// Entero monotono (mayor*10000 + menor*100 + parche) para comparaciones >= en
// scripts/tests y compatibilidad con claves numericas de cache/manifiesto:
// 0.0.45 -> 45, 0.1.0 -> 100, 1.0.0 -> 10000.
constexpr int versionRuntimeScript =
    versionApiMayor * 10000 + versionApiMenor * 100 + versionApiParche;
struct ApiScriptGameObject {
    // --- v1 (original) ---
    const char* (*nombre)(const void* objeto);
    // Posicion y escala son valores locales del componente Transform.
    float (*posicionX)(const void* objeto);
    float (*posicionY)(const void* objeto);
    float (*posicionZ)(const void* objeto);
    void (*fijarPosicion)(void* objeto, float x, float y, float z);
    void (*fijarEscala)(void* objeto, float x, float y, float z);
    void (*fijarRotacionEjes)(void* objeto, float angulo, float x, float y,
                              float z);
    void (*imprimirConsola)(const char* texto);

    // --- v2: getters de transform que faltaban (rotacion y escala) ---
    // El angulo se expone en radianes y el eje es unitario. El componente
    // Transform conserva internamente el angulo en grados.
    float (*rotacionAngulo)(const void* objeto);
    float (*rotacionEjeX)(const void* objeto);
    float (*rotacionEjeY)(const void* objeto);
    float (*rotacionEjeZ)(const void* objeto);
    // Escala por eje.
    float (*escalaX)(const void* objeto);
    float (*escalaY)(const void* objeto);
    float (*escalaZ)(const void* objeto);

    // --- v3: movimiento de cuerpos fisicos ---
    // Devuelve true si el objeto tiene RigidBody; la velocidad es mundial.
    bool (*fijarVelocidadHorizontal)(void* objeto, float x, float z);
    // Solo salta si el cuerpo activo esta apoyado.
    bool (*saltar)(void* objeto, float velocidad);

    // --- v4: tags y datos de contacto ---
    const char* (*etiqueta)(const void* objeto);
    bool (*tieneEtiqueta)(const void* objeto, const char* etiqueta);
    void* (*objetoDeCollider)(const void* collider);

    // --- v5: propiedades fisicas del RigidBody (si no hay cuerpo, los
    // getters devuelven 0/false y los setters devuelven false) ---
    // Masa (0 = estatico).
    float (*masa)(const void* objeto);
    bool (*fijarMasa)(void* objeto, float masa);
    // Gravedad por cuerpo: sin ella el cuerpo no cae; la escala multiplica
    // la gravedad global del mundo (1 = igual, 0 = flota).
    bool (*usaGravedad)(const void* objeto);
    bool (*fijarUsoGravedad)(void* objeto, bool usar);
    float (*escalaGravedad)(const void* objeto);
    bool (*fijarEscalaGravedad)(void* objeto, float escala);
    // Friccion de contacto (0 = desliza).
    float (*friccion)(const void* objeto);
    bool (*fijarFriccion)(void* objeto, float friccion);
    // Freeze por ejes (eje: 0 = X, 1 = Y, 2 = Z).
    bool (*posicionCongelada)(const void* objeto, int eje);
    bool (*fijarFreezePosicion)(void* objeto, bool x, bool y, bool z);
    bool (*rotacionCongelada)(const void* objeto, int eje);
    bool (*fijarFreezeRotacion)(void* objeto, bool x, bool y, bool z);

    // --- v6 (runtime v14): particulas, Animador2D/Sprite, activo y material ---
    // EmisorParticulas: devuelve false si el objeto no tiene emisor.
    bool (*emisorActivo)(const void* objeto);
    bool (*emisorEstablecerActivo)(void* objeto, bool activo);
    bool (*emisorFijarTasa)(void* objeto, int cantidadPorSegundo);
    // Suelta N particulas inmediatas en la posicion global del objeto.
    bool (*emisorEmitirRafaga)(void* objeto, int cantidad);
    // Animador2D y SpriteRenderer: devuelve false si falta el componente.
    bool (*animador2DFijarRango)(void* objeto, int primerFrame, int ultimoFrame,
                                 float fps, bool bucle);
    bool (*animador2DReproducir)(void* objeto, bool reproduciendo);
    bool (*animador2DReiniciar)(void* objeto);
    bool (*spriteFijarTinte)(void* objeto, float r, float g, float b, float a);
    bool (*spriteFijarFlipX)(void* objeto, bool flip);
    // Estado activo del objeto en la jerarquia (acompana a GameObject::state).
    bool (*estaActivo)(const void* objeto);
    void (*fijarActivo)(void* objeto, bool activo);
    // Propiedades dinamicas de Material (parpadeo de dano, emision).
    bool (*materialFijarDifuso)(void* objeto, float r, float g, float b);
    bool (*materialFijarEmision)(void* objeto, float r, float g, float b);

    // --- v7 (runtime v15): control de AnimadorTransform (keyframes 3D/2D) ---
    bool (*animadorClip)(void* objeto, const char* rutaClip);
    bool (*animadorReproducir)(void* objeto);
    bool (*animadorPausar)(void* objeto);
    bool (*animadorReiniciar)(void* objeto);

    // --- v8 (runtime v16): control de AnimadorEsqueletico (skinning GPU) ---
    bool (*esqueletoReproducirClip)(void* objeto, const char* nombreClip,
                                    float duracionBlend, bool bucle);
    bool (*esqueletoFijarVelocidad)(void* objeto, float velocidad);
    bool (*esqueletoPausar)(void* objeto);
    bool (*esqueletoReanudar)(void* objeto);

    // --- v9 (runtime v17): control de CameraComponent (zoom/FOV) ---
    bool (*camaraFijarFov)(void* objeto, float fovGrados);
    float (*camaraObtenerFov)(const void* objeto);

    // --- v10 (runtime v18): tintado por region en Materiales ---
    bool (*materialRegionFijarDifuso)(void* objeto, const char* region,
                                      float r, float g, float b);
    bool (*materialRegionFijarEmision)(void* objeto, const char* region,
                                       float r, float g, float b);

    // --- v11 (runtime v20): consultas en espacio mundo sobre Terreno ---
    // Altura de la superficie del terreno en (x, z) mundial; 0 si no tiene Terreno.
    float (*terrenoObtenerAltura)(const void* objeto, float x, float z);
    // Normal unitaria mundial en (x, z); false si el objeto no tiene Terreno/datos.
    bool (*terrenoObtenerNormal)(const void* objeto, float x, float z,
                                 float* outNx, float* outNy, float* outNz);
    // true si (x, z) mundial cae sobre una celda marcada como hueco.
    bool (*terrenoEsHueco)(const void* objeto, float x, float z);
    // Indice de la capa dominante en (x, z) mundial (0..N-1), o -1 si no hay datos.
    int (*terrenoObtenerCapaDominante)(const void* objeto, float x, float z);
    // Cambia la textura del SpriteRenderer en runtime (ruta relativa a src/ o absoluta).
    bool (*spriteFijarTextura)(void* objeto, const char* ruta);

    // --- v12 (runtime v28): parametros de diagrama de estados de animacion ---
    // Actuan sobre Animador2D, AnimadorTransform o AnimadorEsqueletico del objeto.
    bool (*animSetBool)(void* objeto, const char* parametro, bool valor);
    bool (*animSetInt)(void* objeto, const char* parametro, int valor);
    bool (*animSetFloat)(void* objeto, const char* parametro, float valor);
    bool (*animTrigger)(void* objeto, const char* parametro);
    const char* (*animEstadoActual)(const void* objeto);

    // --- v13 (runtime v36): rotacion Euler/cuaternion y plano cercano de camara ---
    // Angulos en radianes (orden intrinseco Y-X-Z: yaw, pitch, roll).
    void (*fijarRotacionEuler)(void* objeto, float pitchRad, float yawRad,
                               float rollRad);
    void (*fijarRotacionCuaternion)(void* objeto, float x, float y, float z,
                                    float w);
    bool (*camaraFijarNearPlane)(void* objeto, float nearPlane);
    float (*camaraObtenerNearPlane)(const void* objeto);

    // --- v14 (runtime v37): capas de dibujado 3D (Render Layers / Viewmodel) ---
    // capa: 0 = Mundo, 1 = PrimerPlano (Viewmodel), 2 = Overlay3D.
    bool (*modeloFijarCapaDibujo)(void* objeto, int capa);
    int (*modeloObtenerCapaDibujo)(const void* objeto);
    bool (*camaraFijarNearPrimerPlano)(void* objeto, float nearPlane);
    float (*camaraObtenerNearPrimerPlano)(const void* objeto);
    bool (*camaraFijarFovPrimerPlano)(void* objeto, float fovGrados);
    float (*camaraObtenerFovPrimerPlano)(const void* objeto);

    // --- v15 (runtime v38): etiqueta dinamica y activacion de RigidBody ---
    void (*fijarEtiqueta)(void* objeto, const char* etiqueta);
    bool (*rigidBodyFijarActivo)(void* objeto, bool activo);
    bool (*rigidBodyEstaActivo)(const void* objeto);

    // --- v16 (runtime v39): transform global, direccion de emisor y sockets ---
    float (*posicionGlobalX)(const void* objeto);
    float (*posicionGlobalY)(const void* objeto);
    float (*posicionGlobalZ)(const void* objeto);
    void (*adelanteGlobal)(const void* objeto, float* outX, float* outY, float* outZ);
    bool (*emisorFijarDireccion)(void* objeto, float x, float y, float z);
    bool (*socketFijarHueso)(void* objeto, const char* nombreHueso);
    bool (*esqueletoPosicionHueso)(const void* objeto, const char* nombreHueso,
                                   float* outX, float* outY, float* outZ);

    // --- v17 (runtime v40): bounds locales de malla y dinamica 3D nativa ---
    // Devuelve el AABB local (sin escala del Transform) del Model del objeto.
    bool (*modeloBoundsLocal)(const void* objeto,
                              float* minX, float* minY, float* minZ,
                              float* maxX, float* maxY, float* maxZ);
    // Impulsos y velocidades 3D sobre RigidBody dinamico (masa > 0).
    // rigidBodyAplicarImpulsoEnPunto recibe (px, py, pz) en coordenadas de mundo.
    bool (*rigidBodyAplicarImpulso)(void* objeto, float x, float y, float z);
    bool (*rigidBodyAplicarImpulsoEnPunto)(void* objeto,
                                           float ix, float iy, float iz,
                                           float px, float py, float pz);
    bool (*rigidBodyAplicarTorque)(void* objeto, float x, float y, float z);
    bool (*rigidBodyFijarVelocidadLineal)(void* objeto, float x, float y, float z);
    bool (*rigidBodyObtenerVelocidadLineal)(const void* objeto,
                                            float* outX, float* outY, float* outZ);
    bool (*rigidBodyFijarVelocidadAngular)(void* objeto, float x, float y, float z);
    bool (*rigidBodyObtenerVelocidadAngular)(const void* objeto,
                                             float* outX, float* outY, float* outZ);

    // --- v18 (runtime v41): transform completo de hueso, root motion y mascara de huesos ---
    // Devuelve posicion mundial (outPos3: x,y,z) y rotacion mundial normalizada
    // (outQuat4: qx,qy,qz,qw) del hueso animado en el AnimadorEsqueletico del objeto.
    bool (*esqueletoTransformHueso)(const void* objeto, const char* nombreHueso,
                                    float* outPos3, float* outQuat4);
    bool (*animadorFijarIgnorarRootMotion)(void* objeto, bool ignorar);
    bool (*animadorIgnoraRootMotion)(const void* objeto);
    bool (*animadorFijarHuesosOcultos)(void* objeto, const char* listaComas);
    bool (*animadorFijarOcultarHuesosEnSombras)(void* objeto, bool ocultar);

    // --- v19 (runtime v45): transparencia/UV/shaders de Material y malla dinamica ---
    // modoTransparencia: 0 = Opaco, 1 = RecorteAlfa (alpha cutout), 2 = Transparente (alpha blend).
    bool (*materialFijarOpacidad)(void* objeto, float opacidad);
    bool (*materialFijarModoTransparencia)(void* objeto, int modo, float umbralRecorte);
    bool (*materialFijarUvOffset)(void* objeto, float u, float v);
    bool (*materialFijarUvScale)(void* objeto, float u, float v);
    // rutaFragment/rutaVertex: nullptr o "" restaura el shader estandar del motor.
    bool (*materialFijarShader)(void* objeto, const char* rutaFragment, const char* rutaVertex);
    bool (*materialRegionFijarOpacidad)(void* objeto, const char* region, float opacidad);
    bool (*materialRegionFijarUvOffset)(void* objeto, const char* region, float u, float v);
    bool (*materialRegionFijarUvScale)(void* objeto, const char* region, float u, float v);
    // Edicion de vertices en runtime sobre copia dinamica del Model (0 si no hay malla).
    int (*modeloCantidadVertices)(const void* objeto);
    // Copia hasta maxVertices posiciones locales (x,y,z) en outXyz; devuelve cuantos copio.
    int (*modeloLeerVertices)(const void* objeto, float* outXyz, int maxVertices);
    // Clona la malla compartida si hace falta, actualiza posiciones locales y re-sube a GPU.
    bool (*modeloActualizarVertices)(void* objeto, const float* xyz, int cantidadVertices,
                                     bool recalcularNormales);

    // Version de la tabla (siempre al final).
    int version;
};

// Tabla implementada por el motor (ScriptGameObject.cpp). No la usan los
// scripts directamente; el backend se la entrega a IScriptBehaviour::conectarApi.
const ApiScriptGameObject* tablaApi();

} // namespace MotorScript

// Declaraciones adelantadas en el namespace global (los sistemas reales —
// Audio/AudioEngine.h, Scenes/SceneRegistry.h, Input/InputScripts.h — viven
// fuera de MotorScript). El modulo de scripts solo ve punteros opacos.
class AudioEngine;
class SceneRegistry;
class InputScripts;
class EstadoInterfaces;
class PhysicsEngine;
class EditorController;
class SistemaParticulas;

namespace MotorScript {

// Servicios del motor disponibles para scripts, inyectados por GameScene al
// cargar los comportamientos (via ScriptRuntime). Separada de
// ApiScriptGameObject para mantener esa tabla centrada en el GameObject y
// modularidad: audio y busqueda de objetos son servicios de escena, no del
// objeto. Los scripts acceden via `this->servicios->...` (IScriptBehaviour
// expone el puntero `servicios`).
//
// Lo que recibe un oyente de red (v21). Los punteros valen solo durante la
// llamada; para guardar los datos hay que copiarlos.
struct AvisoRedScript {
    int aviso;          // 1..8, ver redSuscribir
    int jugador;        // quien entro, se fue, pidio entrar o mando el mensaje
    int motivo;         // por que se corto o fallo (ver MotivoRed)
    const char* tipo;   // Recibir: tipo del mensaje
    const void* datos;  // Recibir: bytes del mensaje
    int tam;
    int canal;          // Recibir: 0 no confiable, 1 confiable, 2 en orden
    const char* texto;  // PedirEntrada: lo que mando el jugador al conectar;
                        // EscenaListaEnTodos: la escena
    bool aceptar;       // PedirEntrada: ponerlo en false lo deja afuera
};

// Lo que recibe un oyente de escena (v22). Los textos valen solo durante la
// llamada.
struct AvisoEscenaScript {
    int aviso;           // 1 CargarEscena, 2 DescargarEscena
    const char* escena;  // la que se abrio (1) o la que se deja (2)
    const char* otra;    // la que se dejo (1, "" al entrar en Play) o a la que se va (2)
};

// Filtro de suscripcion al sistema global de eventos (v24). Los punteros de
// texto pueden ser nulos o vacios cuando no aplican.
struct FiltroEventoScriptC {
    const char* nombreEvento;  // nombre del evento a suscribir (no nulo ni vacio)
    void* objeto;              // filtro opcional por puntero de GameObject
    const char* etiquetaA;     // filtro opcional por etiqueta de objeto participante
    const char* etiquetaB;     // filtro opcional de par de etiquetas sin importar orden
    const char* claveUnica;    // clave opcional para deduplicacion por instancia de script
};

// Carga util entregada a un oyente del sistema global de eventos (v24). Los
// punteros de texto valen solo durante la llamada al callback.
struct EventoScriptC {
    const char* nombre;
    int origen;           // 1 Motor, 2 Personalizado
    const char* datos;    // payload UTF-8 (texto o JSON)
    void* emisor;         // GameObject opcional que publico el evento
    bool esColision;
    int tipoContacto;     // 1 Inicio, 2 Persistencia, 3 Fin
    void* objetoA;
    void* objetoB;
    void* colliderA;
    void* colliderB;
    int idObjetoA;
    int idObjetoB;
    const char* nombreA;
    const char* nombreB;
    const char* etiquetaA;
    const char* etiquetaB;
    float puntoX;
    float puntoY;
    float puntoZ;
    float normalX;
    float normalY;
    float normalZ;
    float impulso;
    bool esSensor;
};

// Convencion APPEND-ONLY igual que ApiScriptGameObject, con campo `version`
// final para guardas `if (servicios->version >= N)`.
struct ScriptServices {
    // --- v1 ---
    // Reproduce un archivo de audio del proyecto (por RUTA). La ruta es
    // relativa a la raiz de assets (src<nombre>) o absoluta. Devuelve -1 si
    // no hay motor o el archivo no existe (tolerante, no bloquea); sino un
    // handle >= 0 usable con detenerSonido().
    // (v7: la ruta sustituye al nombre del clip del catalogo.)
    int (*reproducirSonido)(const char* ruta, float volumen, bool bucle);
    void (*detenerSonido)(int handle);

    // Busca un GameObject por nombre en la escena (recorrido en preorden del
    // registro). Devuelve nullptr si no existe; el puntero es valido mientras
    // el objeto viva (no crear/destruir objetos desde scripts aun).
    void* (*objetoPorNombre)(const char* nombre);

    // --- v3: otras formas de resolver referencias a objetos ---
    // Busca por id de escena (GameObject::getId); primer coincidente o nullptr.
    void* (*objetoPorId)(int id);
    // Busca por tag el primer objeto que lo tenga; nullptr si ninguno.
    // Util para referencias opcionales (ej. la camara de un controlador).
    void* (*objetoPorEtiqueta)(const char* etiqueta);

    // Consulta de teclado (nombres GLFW, ej. "W", "D0", "SPACE").
    bool (*teclaSostiene)(const char* tecla);      // mantenida apretada
    bool (*teclaPresionada)(const char* tecla);    // este frame (edge press)
    bool (*teclaSoltada)(const char* tecla);       // este frame (edge release)

    // Delta acumulado del mouse en pixeles durante el frame actual (v2).
    float (*deltaMouseX)();
    float (*deltaMouseY)();

    // --- v4: gravedad global y gestion de objetos ---
    // Gravedad del mundo fisico (la que escalan los cuerpos que la usan).
    void (*fijarGravedadGlobal)(float x, float y, float z);
    float (*gravedadGlobalX)();
    float (*gravedadGlobalY)();
    float (*gravedadGlobalZ)();
    // Crea un objeto vacio con ese nombre (o uno por defecto si es nulo/vacio)
    // como hijo de `padre` (raiz si es nulo). Devuelve el puntero de inmediato
    // para configurarlo, pero entra a la escena al final del frame: el
    // puntero es valido mientras el objeto viva. La fisica del frame en curso
    // no lo ve; la del siguiente, si.
    void* (*crearObjeto)(const char* nombre, void* padre);
    // Marca para borrar al final del frame (seguro incluso sobre si mismo).
    bool (*destruirObjeto)(void* objeto);
    // Copia profunda (componentes incluidos) como hija de `padre` (raiz si es
    // nulo). Misma validez diferida que crearObjeto. Los scripts copiados
    // compilan a demanda en su primera actualizacion.
    void* (*clonarObjeto)(const void* original, void* padre);
    // Agrega collider (falla si ya tiene uno) y cuerpo (falla si no hay
    // collider o ya tiene cuerpo). Entran en vigor al final del frame.
    bool (*agregarColliderEsfera)(void* objeto, float radio);
    bool (*agregarColliderCubo)(void* objeto, float radio);
    bool (*agregarRigidBody)(void* objeto, float masa);

    // --- v5: colisiones y raycast (hitscan) ---
    // Resuelve un Collider* a su GameObject duenio. Util en
    // onCollisionEnter/onCollisionStay/onCollisionExit para saber qué objeto
    // recibio el golpe.
    void* (*objetoDeCollider)(const void* collider);
    // Dispara un rayo (hitscan) desde origen en direccion con alcance dado.
    // Llena punto/normal/distancia/collider si hubo impacto.
    bool (*raycast)(float ox, float oy, float oz,
                    float dx, float dy, float dz,
                    float alcance,
                    float* distancia, float* px, float* py, float* pz,
                    float* nx, float* ny, float* nz,
                    void** collider);
    // Ultimo punto de impacto del rayo (valido tras raycast con impacto).
    float (*puntoImpactoX)();
    float (*puntoImpactoY)();
    float (*puntoImpactoZ)();
    // Ultima normal de impacto del rayo.
    float (*normalImpactoX)();
    float (*normalImpactoY)();
    float (*normalImpactoZ)();
    // Distancia al ultimo impacto.
    float (*distanciaImpacto)();

    // --- v6: sistema de prefabs ---
    // Instancia un prefab por nombre como hijo de `padre` (raiz si nulo).
    // Devuelve el puntero a la raiz de la instancia (valido al final del frame).
    void* (*instanciarPrefab)(const char* nombre, void* padre);
    // Lista los nombres de prefabs disponibles en la biblioteca.
    // Devuelve un array terminado en nullptr (el llamador no debe liberar).
    // El array y los nombres que apunta son validos solo hasta la llamada
    // siguiente: copiarlos en el acto si deben retenerse.
    const char** (*listarPrefabs)();

    // --- v7: interfaces web (HUD) ---
    // Manipulacion de las interfaces de la escena desde los scripts. El handle
    // (`interfaz`) es opaco: un puntero al InterfaceComponent del objeto que la
    // tiene. En C++ se obtiene con un campo REFLECT_COMPONENTE (arrastrando el
    // componente a la propiedad) o con interfazDeObjeto(); en Java, con
    // interfazDeObjeto. Toda funcion tolera un handle nulo (no hace nada).
    // Handle de la interfaz del objeto `nombreObjeto`, o nullptr si no existe
    // o no tiene InterfaceComponent.
    void* (*interfazDeObjeto)(const char* nombreObjeto);
    // Estado de visibilidad de la interfaz.
    bool (*interfazActiva)(const void* interfaz);
    void (*interfazEstablecerActiva)(void* interfaz, bool activa);
    // Reemplaza el arbol de estado que el motor entrega a la interfaz. `json`
    // debe ser un objeto JSON; devuelve false si el texto no es valido.
    bool (*interfazEstablecerEstado)(void* interfaz, const char* jsonEstado);
    // Fija un valor en la ruta indicada (JSON Pointer, p. ej. "/jugador/vida";
    // se acepta sin la barra inicial). Crea los objetos intermedios que falten.
    // `valorJson` es un literal JSON de cualquier tipo.
    bool (*interfazEstablecerValor)(void* interfaz, const char* clave,
                                    const char* valorJson);
    // Valor que la interfaz devolvio al motor en la ruta dada, como texto JSON,
    // o nullptr si no existe. El puntero vale hasta la proxima lectura de la
    // misma interfaz.
    const char* (*interfazValor)(void* interfaz, const char* rutaJson);

    // --- v8: musica (por RUTA) ---
    // Reproduce una pista de musica (por RUTA, como los efectos: relativa a la
    // raiz de assets del proyecto o absoluta). Devuelve false si no hay motor
    // o el archivo no existe (queda avisado en el log). Si la pista no esta en
    // la lista del componente `Musica` de la escena, suena sola: al acabarse
    // no hay pista siguiente.
    bool (*reproducirMusica)(const char* ruta, float volumen, float fundido);
    // Detiene la musica (con fundido de salida opcional).
    void (*detenerMusica)(float fundido);
    // Volumen del bus de musica (todas las pistas juntas, de 0 a 1).
    void (*volumenMusica)(float volumen);

    // --- v9: interfaz de juego NATIVA (Canvas que dibuja el motor) ---
    // Mismas reglas que las interfaces web: el handle (`interfaz`) es opaco
    // (un puntero al objeto que tiene el Canvas) y toda funcion tolera un
    // handle nulo (no hace nada). Un widget es un elemento del Canvas y su
    // identificador es el nombre de ese objeto. Se distingue de la interfaz
    // web por el prefijo: son dos sistemas distintos que pueden convivir en
    // la misma escena.
    // Handle del Canvas del objeto `nombreObjeto` (el suyo o el del Canvas que
    // lo contiene), o nullptr si no existe o no esta en un Canvas.
    void* (*interfazNativaDeObjeto)(const char* nombreObjeto);
    // Si el objeto del Canvas esta activo (visible).
    bool (*interfazNativaVisible)(const void* interfaz);
    void (*interfazNativaEstablecerVisible)(void* interfaz, bool visible);
    // Cambia el texto de un elemento (el suyo o, en un boton, el de su hijo
    // con texto). Devuelve false si no hay elemento con ese nombre o no tiene
    // texto.
    bool (*interfazNativaEstablecerTexto)(void* interfaz, const char* idWidget,
                                           const char* texto);
    // Activa o desactiva el objeto del elemento. Devuelve false si no existe.
    bool (*interfazNativaEstablecerVisibleWidget)(void* interfaz,
                                                   const char* idWidget,
                                                   bool visible);
    // Si ese boton se pulso en el frame actual (flanco de pulsacion).
    bool (*interfazNativaBotonPulsado)(void* interfaz, const char* idWidget);

    // --- v11 (runtime v14): botones de mouse, cursor FPS, HUD dinamico y camara ---
    // Botones de mouse (codigos GLFW: 0 = izquierdo, 1 = derecho, 2 = central).
    bool (*botonMouseSostiene)(int boton);
    bool (*botonMousePresionado)(int boton);
    bool (*botonMouseSoltado)(int boton);
    // Bloqueo del cursor en modo juego (FPS/TPS): true captura el cursor para
    // mirar 360 grados; false lo libera para menus con botones del Canvas.
    void (*fijarCursorBloqueado)(bool bloqueado);
    bool (*cursorBloqueado)();
    // Tamano y posicion (los del RectTransformUI) y color de un elemento del
    // Canvas (barras de vida, progreso).
    bool (*interfazNativaEstablecerTamanoWidget)(void* interfaz,
                                                 const char* idWidget, float w,
                                                 float h);
    bool (*interfazNativaEstablecerColorWidget)(void* interfaz,
                                                const char* idWidget, float r,
                                                float g, float b, float a);
    bool (*interfazNativaEstablecerPosicionWidget)(void* interfaz,
                                                   const char* idWidget,
                                                   float x, float y);
    // Cambia la camara activa de la escena al objeto con CameraComponent dado.
    bool (*fijarCamaraActiva)(void* objetoCamara);

    // --- v12 (runtime v17): audio espacial 3D y collider de caja no-uniforme ---
    // Reproduce un sonido posicionado en (x, y, z) del mundo 3D.
    int (*reproducirSonidoEn)(const char* ruta, float x, float y, float z,
                              float volumen, bool bucle);
    // Agrega un CubeCollider con semiejes no-uniformes (hx, hy, hz).
    bool (*agregarColliderCaja)(void* objeto, float hx, float hy, float hz);

    // --- v13 (runtime v18): hover y textura dinamica en el Canvas ---
    bool (*interfazNativaBotonSobre)(const void* interfaz, const char* idWidget);
    bool (*interfazNativaEstablecerTexturaWidget)(void* interfaz,
                                                  const char* idWidget,
                                                  const char* ruta);

    // --- v14 (runtime v19): red multijugador UDP nativa (Host / Cliente) ---
    bool (*redIniciarHost)(int puerto, int maxClientes);
    bool (*redConectar)(const char* ip, int puerto);
    void (*redCerrar)();
    // 0 = desconectado, 1 = host, 2 = conectando, 3 = conectado
    int (*redEstado)();
    // 0 = host, 1..16 = cliente conectado, -1 = desconectado
    int (*redMiPeerId)();
    int (*redCantidadPeers)();
    // peerDestino == -1: broadcast (en host) o al servidor (en cliente).
    bool (*redEnviar)(int peerDestino, const void* datos, int tam, bool confiable);
    // Devuelve los bytes leidos, o 0 si no hay mensajes pendientes. Si el
    // buffer es nulo o mas chico que el mensaje devuelve el tamano necesario
    // en negativo (-tam) y el mensaje queda en la cola para la proxima
    // llamada; ya no se recorta.
    int (*redRecibir)(int* outPeerId, void* buffer, int maxTam);

    // --- v15 (runtime v20): consultas multiples, distancia y listado de HUD ---
    // Llena `salida` (hasta maxCantidad) con todos los objetos con esa etiqueta
    // o nombre; devuelve el total encontrado (aunque supere maxCantidad).
    int (*objetosPorEtiqueta)(const char* etiqueta, void** salida, int maxCantidad);
    int (*objetosPorNombre)(const char* nombre, void** salida, int maxCantidad);
    // Distancia euclidea 3D entre las posiciones globales de dos objetos.
    float (*distanciaEntreObjetos)(const void* a, const void* b);
    // Nombres de los elementos de un Canvas separados por '\n' (valida hasta
    // la siguiente llamada).
    const char* (*interfazNativaListarWidgets)(const void* interfaz);

    // --- v16 (runtime v21): motor de Input Actions para juegos ---
    bool (*accionActiva)(const char* nombre);
    bool (*accionPresionada)(const char* nombre);
    bool (*accionSoltada)(const char* nombre);
    float (*accionValor)(const char* nombre);
    void (*accionEje2D)(const char* nombre, float* outX, float* outY);
    // tipo: 0 = Digital, 1 = Eje1D, 2 = Eje2D
    bool (*accionDefinir)(const char* nombre, int tipo);
    bool (*accionAgregarBinding)(const char* nombre, const char* dispositivo,
                                 const char* codigo, float escala,
                                 int componente);
    bool (*accionReemplazarBindings)(const char* nombre,
                                     const char* dispositivo,
                                     const char* codigo);
    // Ultima tecla o boton pulsado en el frame actual ("" si ninguno).
    const char* (*accionUltimaTeclaPresionada)();
    // JSON del mapa de acciones actual (valido hasta la siguiente llamada).
    const char* (*accionListarJson)();
    // Persiste overrides del jugador en disco (rutaOpcional nula/vacia usa la
    // ruta de perfil por defecto).
    bool (*accionGuardarPerfil)(const char* rutaOpcional);
    // Restablece los bindings a los valores por defecto del proyecto.
    bool (*accionRestablecer)();

    // --- v17 (runtime v22): componente unificado InterfazGrafica (Nativa/Web/Kotlin) ---
    void* (*interfazGraficaDeObjeto)(const char* nombreObjeto);
    bool (*interfazCapaActiva)(const void* interfazGrafica, const char* idCapa);
    bool (*interfazCapaEstablecerActiva)(void* interfazGrafica,
                                         const char* idCapa, bool activa);
    bool (*interfazEstadoFijar)(void* interfazGrafica, const char* clave,
                                const char* valorJson);
    const char* (*interfazEstadoLeer)(const void* interfazGrafica,
                                      const char* clave);
    bool (*interfazCapaBotonPulsado)(const void* interfazGrafica,
                                     const char* idCapa, const char* idWidget);

    // --- v18 (runtime v23): escenas del proyecto ---
    // Pide pasar a la escena con ese nombre (sin distinguir mayusculas) o id.
    // El cambio se aplica al terminar el frame; false si no existe.
    bool (*cargarEscena)(const char* nombre);
    // Nombre de la escena abierta ("" sin escenas).
    const char* (*escenaActual)();
    int (*cantidadEscenas)();
    // Nombre de la escena en esa posicion ("" fuera de rango).
    const char* (*nombreEscena)(int indice);

    // --- v19 (runtime v24): propiedades de la escena abierta ---
    // Los colores van de 0 a 1 y se leen por canal (0 rojo, 1 verde, 2 azul).
    // Sin escena abierta los lectores devuelven 0 (falso) y los demas no
    // hacen nada. Los cambios hechos en Play se descartan al detener, igual
    // que el resto de la escena. fijarGravedadGlobal tambien actualiza la
    // gravedad guardada en las propiedades.
    float (*luzAmbiente)(int canal);
    void (*fijarLuzAmbiente)(float r, float g, float b);
    bool (*nieblaActiva)();
    void (*fijarNieblaActiva)(bool activa);
    float (*colorNiebla)(int canal);
    void (*fijarColorNiebla)(float r, float g, float b);
    // Distancia a la camara donde empieza la niebla y donde ya tapa todo.
    float (*nieblaInicio)();
    float (*nieblaFin)();
    void (*fijarDistanciaNiebla)(float inicio, float fin);

    // --- v20 (runtime v25): tareas en segundo plano ---
    // Cada tarea es del script que la pide y se cancela al detenerlo, al
    // recargarlo o al cambiar de escena. `datos` se pasa a todas las
    // funciones; `liberar` (opcional) se llama una sola vez, siempre, aunque
    // la tarea se cancele, para soltar `datos`. Devuelven un id > 0, o 0 si
    // no se pudo (y entonces ya llamaron a liberar).
    // trabajo corre en un hilo del motor: ahi no se puede usar ningun otro
    // servicio ni la api del objeto (no hacen nada y avisan una vez).
    // alTerminar (opcional) corre despues en el hilo principal, antes del
    // onUpdate del frame siguiente; no se llama si la tarea se cancelo.
    int (*tareaEnSegundoPlano)(void (*trabajo)(void* datos),
                               void (*alTerminar)(void* datos),
                               void (*liberar)(void* datos), void* datos);
    // Desde cualquier hilo: corre funcion en el hilo principal, antes del
    // onUpdate del frame siguiente.
    int (*tareaEnHiloPrincipal)(void (*funcion)(void* datos),
                                void (*liberar)(void* datos), void* datos);
    // Corre funcion en el hilo principal pasados esos segundos de juego (la
    // pausa no cuenta). 0 = el frame siguiente.
    int (*tareaDespues)(float segundos, void (*funcion)(void* datos),
                        void (*liberar)(void* datos), void* datos);
    // true si la tarea seguia pendiente. Un trabajo que ya corre termina (o
    // corta antes si mira tareaCancelada) y su alTerminar no se llama.
    bool (*tareaCancelar)(int id);
    // Dentro de un trabajo: true si se cancelo su tarea.
    bool (*tareaCancelada)();
    bool (*esHiloPrincipal)();

    // --- v21 (runtime v26): red para partidas ---
    // Las funciones v14 siguen andando: redIniciarHost es iniciarServidor
    // sin clave, redCerrar desconecta, redEstado da 0 desconectado,
    // 1 servidor, 2 conectando y 3 conectado, y redEnviar/redRecibir mandan
    // bytes sueltos entre jugadores que ya entraron.
    // Abre la partida en ese puerto (0: uno libre). clave vacia o nula:
    // entra cualquiera. idJuego != 0 deja afuera a otros juegos. ipEscucha
    // vacia: todas las interfaces. jugadorLocal false: servidor dedicado, sin
    // jugador 0.
    bool (*redIniciarServidor)(int puerto, int maxJugadores, const char* clave,
                               unsigned idJuego, const char* ipEscucha,
                               bool jugadorLocal);
    // direccion puede ser una IP o un nombre ("mi-servidor.com"); un nombre
    // se busca sin trabar el juego. datosEntrada es un texto para el
    // servidor (por ejemplo el nombre del jugador, hasta 256 bytes). El
    // resultado llega por los avisos Conectarse o FallarConexion.
    bool (*redConectarA)(const char* direccion, int puerto, const char* clave,
                         const char* datosEntrada, unsigned idJuego);
    // Solo el servidor. El jugador se entera con el motivo Expulsado.
    bool (*redExpulsar)(int jugador);
    // Ids de los jugadores en la partida (incluido el 0 del servidor y el
    // propio). Llena hasta maxCantidad y devuelve el total.
    int (*redJugadores)(int* salida, int maxCantidad);
    // Ida y vuelta en milisegundos (-1 si no se sabe) y fraccion de paquetes
    // perdidos (0..1). En el cliente, del servidor (jugador 0).
    float (*redPing)(int jugador);
    float (*redPerdida)(int jugador);
    // Motivo de la ultima desconexion o falla (0 ninguno).
    int (*redUltimoMotivo)();
    // destino -1: a todos (servidor) o al servidor (cliente). tipo: hasta 32
    // letras. canal 0 no confiable (hasta 1100 bytes), 1 confiable, 2 en
    // orden (hasta 64 KB).
    bool (*redEnviarMensaje)(int destino, const char* tipo, const void* datos,
                             int tam, int canal);
    // Mensajes que no tomo ningun oyente. Devuelve 1 si saco uno (outTam con
    // su tamano), 0 si no hay, y -1 si buffer es chico: outTam dice cuanto
    // hace falta y el mensaje queda para la proxima.
    int (*redRecibirMensaje)(int* outJugador, char* outTipo, int maxTipo,
                             int* outCanal, void* buffer, int maxTam, int* outTam);
    // Llama a oyente en el hilo principal cada vez que pasa `aviso`:
    // 1 ConectarJugador, 2 DesconectarJugador, 3 Conectarse, 4 FallarConexion,
    // 5 PerderConexion, 6 PedirEntrada, 7 Recibir (tipo vacio o nulo: todos;
    // si no, solo ese tipo), 8 EscenaListaEnTodos (v22). El oyente es del script que lo registra y se
    // quita solo al detenerlo. liberar (opcional) se llama una sola vez al
    // quitarlo. Devuelve un id > 0, o 0 si no se pudo (y ya llamo a liberar).
    int (*redSuscribir)(int aviso, const char* tipo,
                        void (*oyente)(void* datos, AvisoRedScript* aviso),
                        void (*liberar)(void* datos), void* datos);
    bool (*redDesuscribir)(int id);

    // --- v22 (runtime v27): escenas y datos de la partida ---
    // Como cargarEscena, por posicion en la lista de escenas del proyecto.
    // Solo vale el primer pedido de cada frame: los demas devuelven false.
    bool (*cargarEscenaIndice)(int indice);
    // Vuelve a cargar la escena abierta desde el principio.
    bool (*recargarEscena)();
    // Id de la escena abierta ("" sin escenas) y su posicion (-1).
    const char* (*escenaActualId)();
    int (*escenaActualIndice)();
    bool (*existeEscena)(const char* nombreOId);
    // Llama a oyente en el hilo principal: 1 CargarEscena, cuando la escena
    // nueva esta abierta y todos sus scripts pasaron por onStart (tambien al
    // entrar en Play); 2 DescargarEscena, a los scripts de la escena que se
    // deja, antes de su onStop. El oyente es del script que lo registra y se
    // quita solo al detenerlo. Devuelve un id > 0, o 0 (y ya llamo a liberar).
    int (*escenaSuscribir)(int aviso,
                           void (*oyente)(void* datos, const AvisoEscenaScript* aviso),
                           void (*liberar)(void* datos), void* datos);
    bool (*escenaDesuscribir)(int id);
    // Solo el servidor: pasa a esa escena junto con todos los jugadores. Los
    // clientes cargan y avisan; cuando estan todos llega el aviso de red 8
    // EscenaListaEnTodos. Mientras una escena carga, los mensajes de red
    // esperan a los scripts nuevos. false si no es servidor, si la escena no
    // existe o si el cambio anterior no termino.
    bool (*redCambiarEscenaParaTodos)(const char* nombre);
    // Datos de la partida: sobreviven a los cambios de escena y a las
    // recargas de scripts, y se borran al detener el juego. Clave de 1 a 256
    // letras. Los textos devueltos valen hasta la proxima llamada a partida*.
    bool (*partidaFijarNumero)(const char* clave, double valor);
    bool (*partidaFijarTexto)(const char* clave, const char* valor);
    bool (*partidaFijarLogico)(const char* clave, bool valor);
    // false si valorJson no es JSON valido.
    bool (*partidaFijarJson)(const char* clave, const char* valorJson);
    // 0 no existe, 1 numero, 2 texto, 3 logico, 4 JSON (lista u objeto).
    int (*partidaTipo)(const char* clave);
    // Sin la clave, o de otro tipo: porDefecto (texto: nullptr).
    double (*partidaNumero)(const char* clave, double porDefecto);
    const char* (*partidaTexto)(const char* clave);
    bool (*partidaLogico)(const char* clave, bool porDefecto);
    // Cualquier valor como JSON; nullptr sin la clave.
    const char* (*partidaJson)(const char* clave);
    bool (*partidaBorrar)(const char* clave);
    void (*partidaLimpiar)();
    // Claves en orden alfabetico (nullptr fuera de rango).
    int (*partidaCantidad)();
    const char* (*partidaClave)(int indice);
    // Todo a un archivo JSON (ruta relativa a la carpeta de trabajo del
    // juego) y de vuelta; cargar reemplaza todo y, si falla, no cambia nada.
    bool (*partidaGuardar)(const char* ruta);
    bool (*partidaCargar)(const char* ruta);

    // --- v23 (runtime v29): transferir y mantener objetos entre escenas ---
    // Marca la instancia (y su subarbol de hijos) para llevarla a la escena
    // destino en el proximo cambio de escena (transferencia puntual).
    bool (*llevarObjetoAEscena)(void* objeto);
    // Marca o desmarca la instancia como persistente entre escenas: sobrevive
    // a todos los cambios de escena hasta desmarcarla, destruirla o salir de Play.
    bool (*mantenerObjetoEntreEscenas)(void* objeto, bool mantener);
    bool (*esObjetoPersistente)(const void* objeto);

    // --- v24 (runtime v30): sistema global de eventos y colisiones ---
    std::int64_t (*eventoSuscribir)(
        const FiltroEventoScriptC* filtro,
        void (*oyente)(void* datos, const EventoScriptC* evento),
        void (*liberar)(void* datos), void* datos);
    bool (*eventoDesuscribir)(std::int64_t id);
    bool (*eventoPublicar)(const char* nombre, const char* datos, void* emisor);
    bool (*eventoEsDelMotor)(const char* nombre);
    int (*eventoCantidadSuscriptores)(const char* nombre);
    // true si el handle corresponde a un GameObject vivo en la escena actual.
    bool (*objetoValido)(const void* objeto);

    // --- v25 (runtime v31): boton mantenido en UI nativa y capas ---
    // true mientras algun puntero (raton o dedo tactil) mantiene pulsado el
    // boton del Canvas o de la capa nativa/Kotlin de InterfazGrafica.
    bool (*interfazNativaBotonSostiene)(const void* interfaz, const char* idWidget);
    bool (*interfazCapaBotonSostiene)(const void* interfazGrafica,
                                      const char* idCapa, const char* idWidget);
    bool (*interfazCapaBotonSobre)(const void* interfazGrafica,
                                   const char* idCapa, const char* idWidget);

    // --- v26 (runtime v32): musica con bucle/estado, busqueda activa,
    // persistencia unica, guardado portable de usuario y boton sostenido global ---
    bool (*reproducirMusicaBucle)(const char* ruta, float volumen,
                                  float fundido, bool bucle);
    const char* (*musicaActual)();
    bool (*musicaSonando)();
    void* (*objetoActivoPorNombre)(const char* nombre);
    bool (*mantenerObjetoUnicoEntreEscenas)(void* objeto, const char* clave);
    const char* (*directorioGuardado)();
    bool (*partidaGuardarEnUsuario)(const char* nombreArchivoRelativo);
    bool (*partidaCargarDeUsuario)(const char* nombreArchivoRelativo);
    int (*partidaGuardarEnUsuarioAsincrono)(
        const char* nombreArchivoRelativo,
        void (*alTerminar)(void* datos, bool ok),
        void (*liberar)(void* datos), void* datos);
    bool (*interfazNativaAlgunBotonSostenido)(const void* interfaz);
    bool (*interfazCapaAlgunBotonSostenido)(const void* interfazGrafica,
                                            const char* idCapa);

    // --- v27 (runtime v33): mantenerUnico cross-scene, guardado/carga parcial
    // de DatosPartida por prefijo/mezcla y suscripcion reactiva de cambios ---
    bool (*mantenerObjetoUnicoEntreEscenasOpciones)(
        void* objeto, const char* clave, bool reemplazarCopiasPorNombre);
    bool (*partidaGuardarEnUsuarioPorPrefijo)(const char* nombreArchivoRelativo,
                                              const char* prefijo);
    int (*partidaGuardarEnUsuarioPorPrefijoAsincrono)(
        const char* nombreArchivoRelativo, const char* prefijo,
        void (*alTerminar)(void* datos, bool ok),
        void (*liberar)(void* datos), void* datos);
    bool (*partidaCargarDeUsuarioOpciones)(const char* nombreArchivoRelativo,
                                           bool mezclar);
    std::uint64_t (*partidaSuscribirCambio)(
        const char* claveOPrefijo, bool esPrefijo,
        void (*cb)(void* datos, const char* clave),
        void (*liberar)(void* datos), void* datos);
    bool (*partidaDesuscribirCambio)(std::uint64_t id);

    // --- v28 (runtime v34): efectos de pantalla (postproceso) ---
    // Prende, funde o apaga un efecto. `nombre` es la ruta de un fragment del
    // proyecto terminada en .frag o .glsl (relativa a la raiz de assets).
    // `intensidad` va de 0 (apagado) a 1; `segundos` es el tiempo para
    // llegar a ella (0 = de una vez). Devuelve false si el nombre no es un
    // fragment. Solo se ven en el juego, no en la vista del editor, y se
    // apagan al detener la partida o cambiar de escena.
    bool (*fijarEfectoPantalla)(const char* nombre, float intensidad,
                                float segundos);
    // Intensidad actual del efecto (0 si esta apagado).
    float (*efectoPantalla)(const char* nombre);
    // Uno de los cuatro parametros del efecto (indice 0 a 3: x y z w de
    // uParametros en el shader). Se puede fijar antes de prenderlo.
    bool (*fijarParametroEfectoPantalla)(const char* nombre, int indice,
                                         float valor);
    // Apaga todos los efectos de una vez.
    void (*quitarEfectosPantalla)();

    // --- v29 (runtime v35): capas de colision, cuerpos dormidos y calidad ---
    // Como raycast, pero solo toca los cuerpos de las capas de la mascara
    // (bit 0 = capa 0; las capas se nombran en el proyecto).
    bool (*raycastCapas)(float ox, float oy, float oz,
                         float dx, float dy, float dz,
                         float alcance, unsigned int mascaraCapas,
                         float* distancia, float* px, float* py, float* pz,
                         float* nx, float* ny, float* nz,
                         void** collider);
    // Bit de una capa por su nombre (0 si no existe): para armar mascaras.
    unsigned int (*mascaraDeCapa)(const char* nombre);
    // true si el RigidBody del objeto esta dormido (quieto y fuera de la
    // simulacion hasta que algo lo toque).
    bool (*cuerpoDormido)(const void* objeto);
    // Despierta el RigidBody del objeto. false si no tiene.
    bool (*despertarCuerpo)(void* objeto);
    // Perfil de calidad vigente: "bajo", "medio", "alto" o "personalizado".
    const char* (*calidadPerfil)();
    // Aplica un perfil de calidad mientras dura la partida (no se guarda en
    // el proyecto; para recordarlo, usar los datos de la partida).
    bool (*calidadFijarPerfil)(const char* perfil);

    // --- v30 (runtime v38): raycast excluyendo un GameObject concreto ---
    // Como raycastCapas, pero ignora impactos sobre `ignorarObjeto` (ej. el
    // propio tirador o agente cuyo collider rodea el origen del rayo).
    bool (*raycastIgnorando)(float ox, float oy, float oz,
                             float dx, float dy, float dz,
                             float alcance, unsigned int mascaraCapas,
                             const void* ignorarObjeto,
                             float* distancia, float* px, float* py, float* pz,
                             float* nx, float* ny, float* nz,
                             void** collider);

    // --- v31 (runtime v39): navegacion 2.5D nativa (NavGrid2D + A*) ---
    bool (*navHornear)(float minX, float minZ, float maxX, float maxZ,
                       float tamCelda);
    int (*navBuscarCamino)(float ax, float ay, float az,
                           float bx, float by, float bz,
                           float* outPuntosXYZ, int maxPuntos);

    // --- v32 (runtime v42): bus de efectos, volumen/atenuacion por handle,
    // cierre de juego, servicios de ventana, escala de tiempo, conteo sin tope,
    // Canvas alfa de grupo + deslizador/casilla/desplegable y pantalla de carga ---
    void (*volumenEfectos)(float volumen);
    void (*fijarVolumenSonido)(int handle, float volumen);
    void (*fijarPosicionSonido)(int handle, float x, float y, float z);
    void (*fijarAtenuacionSonido)(int handle, float distMin, float rolloff,
                                  float distMax);
    int (*reproducirSonidoEnConAtenuacion)(const char* ruta,
                                           float x, float y, float z,
                                           float volumen, bool bucle,
                                           float distMin, float rolloff,
                                           float distMax);
    void (*cerrarJuego)();
    int (*ventanaAncho)();
    int (*ventanaAlto)();
    bool (*ventanaFijarResolucion)(int ancho, int alto);
    bool (*ventanaPantallaCompleta)();
    bool (*ventanaFijarPantallaCompleta)(bool activo);
    bool (*ventanaVsync)();
    bool (*ventanaFijarVsync)(bool activo);
    void (*fijarEscalaTiempo)(float escala);
    float (*escalaTiempo)();
    float (*deltaTimeSinEscala)();
    int (*cantidadObjetosPorEtiqueta)(const char* etiqueta);
    int (*cantidadObjetosPorNombre)(const char* nombre);
    bool (*interfazNativaEstablecerAlfaGrupo)(void* interfaz, const char* idWidget,
                                              float alfa);
    float (*interfazNativaAlfaGrupo)(const void* interfaz, const char* idWidget);
    float (*interfazNativaValor)(const void* interfaz, const char* idWidget);
    bool (*interfazNativaFijarValor)(void* interfaz, const char* idWidget,
                                     float valor);
    bool (*interfazNativaMarcado)(const void* interfaz, const char* idWidget);
    bool (*interfazNativaFijarMarcado)(void* interfaz, const char* idWidget,
                                       bool marcado);
    int (*interfazNativaIndiceSeleccionado)(const void* interfaz,
                                            const char* idWidget);
    bool (*interfazNativaFijarIndiceSeleccionado)(void* interfaz,
                                                  const char* idWidget,
                                                  int indice);
    bool (*interfazNativaFijarOpciones)(void* interfaz, const char* idWidget,
                                        const char* opcionesSaltoLinea);
    bool (*interfazNativaValorCambio)(const void* interfaz,
                                      const char* idWidget);
    void (*pantallaCargaFijarActiva)(bool activa);
    void (*pantallaCargaFijarImagen)(const char* rutaImagen);
    void (*pantallaCargaFijarTexto)(const char* texto);
    void (*pantallaCargaFijarColorFondo)(float r, float g, float b, float a);
    bool (*pantallaCargaVisible)();

    // Version de la tabla (siempre al final).
    int version;
};

// Tabla de servicios de escena para scripts (audio, busqueda, teclado).
const ScriptServices* tablaServicios();

// Cablea el contexto real de la escena. GameScene la llama al entrar en
// simulacion y, despues de onStop, con todos los punteros nulos para
// desconectar; al desconectar tambien se detienen los handles de audio creados
// por scripts y se descartan las peticiones de objetos sin aplicar.
// ScriptGameObject no depende de las cabeceras de Audio/Scenes/Input.
void inyectarServiciosScript(
    AudioEngine* audio, SceneRegistry* escena, InputScripts* input,
    PhysicsEngine* fisica = nullptr, EditorController* editor = nullptr,
    EstadoInterfaces* interfaces = nullptr,
    SistemaParticulas* particulas = nullptr,
    bool (*fijarCamara)(void* contexto, GameObject* camara) = nullptr,
    void* contextoCamara = nullptr);

// Escenas que ve un juego en marcha. GameScene las cablea al entrar en Play y
// las desconecta (nullptr) al salir. Los textos devueltos valen hasta el
// siguiente cambio de escena.
struct ServiciosEscenasScript {
    void* contexto = nullptr;
    bool (*solicitar)(void* contexto, const char* nombre) = nullptr;
    const char* (*actual)(void* contexto) = nullptr;
    int (*cantidad)(void* contexto) = nullptr;
    const char* (*nombre)(void* contexto, int indice) = nullptr;
    bool (*solicitarIndice)(void* contexto, int indice) = nullptr;
    bool (*recargar)(void* contexto) = nullptr;
    const char* (*actualId)(void* contexto) = nullptr;
    int (*actualIndice)(void* contexto) = nullptr;
    bool (*existe)(void* contexto, const char* nombre) = nullptr;
    bool (*llevarObjeto)(void* contexto, void* objeto) = nullptr;
    bool (*mantenerObjeto)(void* contexto, void* objeto, bool mantener) = nullptr;
    bool (*esPersistente)(void* contexto, const void* objeto) = nullptr;
    bool (*mantenerUnico)(void* contexto, void* objeto, const char* clave) = nullptr;
    bool (*mantenerUnicoOpciones)(void* contexto, void* objeto,
                                  const char* clave,
                                  bool reemplazarCopiasPorNombre) = nullptr;
};
void inyectarEscenasScript(const ServiciosEscenasScript* servicios);

// Aplica las peticiones de crear/clonar/destruir/agregar acumuladas por los
// scripts durante el frame. La llama GameScene al terminar de actualizar los
// objetos (mutar la escena a mitad del recorrido invalidaria el iterador).
void procesarPeticionesObjetos();

// Espera a que terminen las escrituras asincronas de guardado de usuario en
// vuelo (usado al detener Play y antes de apagar el pool compartido).
void esperarGuardadosUsuarioPendientes();

// Estado compartido v32 entre scripts, GameScene y el bucle principal.
struct EstadoPantallaCarga {
    bool habilitada = true;
    bool visible = false;
    char rutaImagen[512] = "";
    char texto[256] = "Cargando...";
    float colorFondo[4] = {0.05f, 0.06f, 0.08f, 1.0f};
};
bool cierreJuegoSolicitado() noexcept;
bool consumirSolicitudCierreJuego() noexcept;
void fijarDeltaTimeSinEscala(float dt) noexcept;
float obtenerEscalaTiempo() noexcept;
void fijarEscalaTiempoMotor(float escala) noexcept;
const EstadoPantallaCarga& estadoPantallaCarga() noexcept;
void fijarPantallaCargaVisibleMotor(bool visible) noexcept;
void reiniciarEstadoRuntimeV32() noexcept;
// Captura/restaura el estado de ventana del editor al entrar y salir de Play
// para que los scripts que cambien resolucion/fullscreen/vsync no alteren el editor.
void capturarEstadoVentanaEditor() noexcept;
void restaurarEstadoVentanaEditorSiModificada() noexcept;

} // namespace MotorScript

#endif // SCRIPTGAMEOBJECT_H