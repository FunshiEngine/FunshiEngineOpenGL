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
#ifndef SDK_RUST_EMBEBIDO_H
#define SDK_RUST_EMBEBIDO_H

// Modulo funshi_sdk.rs precompilado como libfunshi_sdk.rlib una sola vez por
// version del runtime. Provee wrappers seguros sobre la ABI C de FunshiEngineGL
// (ApiScriptGameObject + ScriptServices) y la macro `funshi_script!`.
namespace SdkRustEmbebido {

inline constexpr int kVersionAbiRust = 1;

inline constexpr const char* kCodigoSdk = R"RUST(
#![allow(dead_code, non_snake_case)]

use std::ffi::{CStr, CString};
use std::os::raw::{c_char, c_int, c_void};

pub const VERSION_ABI_RUST: i32 = 1;

#[repr(C)]
pub struct ApiScriptGameObject {
    pub nombre: extern "C" fn(*const c_void) -> *const c_char,
    pub posicion_x: extern "C" fn(*const c_void) -> f32,
    pub posicion_y: extern "C" fn(*const c_void) -> f32,
    pub posicion_z: extern "C" fn(*const c_void) -> f32,
    pub fijar_posicion: extern "C" fn(*mut c_void, f32, f32, f32),
    pub fijar_escala: extern "C" fn(*mut c_void, f32, f32, f32),
    pub fijar_rotacion_ejes: extern "C" fn(*mut c_void, f32, f32, f32, f32),
    pub imprimir_consola: extern "C" fn(*const c_char),
    pub rotacion_angulo: extern "C" fn(*const c_void) -> f32,
    pub rotacion_eje_x: extern "C" fn(*const c_void) -> f32,
    pub rotacion_eje_y: extern "C" fn(*const c_void) -> f32,
    pub rotacion_eje_z: extern "C" fn(*const c_void) -> f32,
    pub escala_x: extern "C" fn(*const c_void) -> f32,
    pub escala_y: extern "C" fn(*const c_void) -> f32,
    pub escala_z: extern "C" fn(*const c_void) -> f32,
    pub fijar_velocidad_horizontal: extern "C" fn(*mut c_void, f32, f32) -> bool,
    pub saltar: extern "C" fn(*mut c_void, f32) -> bool,
    pub etiqueta: extern "C" fn(*const c_void) -> *const c_char,
    pub tiene_etiqueta: extern "C" fn(*const c_void, *const c_char) -> bool,
    pub objeto_de_collider: extern "C" fn(*const c_void) -> *mut c_void,
    pub masa: extern "C" fn(*const c_void) -> f32,
    pub fijar_masa: extern "C" fn(*mut c_void, f32) -> bool,
    pub usa_gravedad: extern "C" fn(*const c_void) -> bool,
    pub fijar_uso_gravedad: extern "C" fn(*mut c_void, bool) -> bool,
    pub escala_gravedad: extern "C" fn(*const c_void) -> f32,
    pub fijar_escala_gravedad: extern "C" fn(*mut c_void, f32) -> bool,
    pub friccion: extern "C" fn(*const c_void) -> f32,
    pub fijar_friccion: extern "C" fn(*mut c_void, f32) -> bool,
    pub posicion_congelada: extern "C" fn(*const c_void, c_int) -> bool,
    pub fijar_freeze_posicion: extern "C" fn(*mut c_void, bool, bool, bool) -> bool,
    pub rotacion_congelada: extern "C" fn(*const c_void, c_int) -> bool,
    pub fijar_freeze_rotacion: extern "C" fn(*mut c_void, bool, bool, bool) -> bool,
    pub emisor_activo: extern "C" fn(*const c_void) -> bool,
    pub emisor_establecer_activo: extern "C" fn(*mut c_void, bool) -> bool,
    pub emisor_fijar_tasa: extern "C" fn(*mut c_void, c_int) -> bool,
    pub emisor_emitir_rafaga: extern "C" fn(*mut c_void, c_int) -> bool,
    pub animador2d_fijar_rango: extern "C" fn(*mut c_void, c_int, c_int, f32, bool) -> bool,
    pub animador2d_reproducir: extern "C" fn(*mut c_void, bool) -> bool,
    pub animador2d_reiniciar: extern "C" fn(*mut c_void) -> bool,
    pub sprite_fijar_tinte: extern "C" fn(*mut c_void, f32, f32, f32, f32) -> bool,
    pub sprite_fijar_flip_x: extern "C" fn(*mut c_void, bool) -> bool,
    pub esta_activo: extern "C" fn(*const c_void) -> bool,
    pub fijar_activo: extern "C" fn(*mut c_void, bool),
    pub material_fijar_difuso: extern "C" fn(*mut c_void, f32, f32, f32) -> bool,
    pub material_fijar_emision: extern "C" fn(*mut c_void, f32, f32, f32) -> bool,
    pub animador_clip: extern "C" fn(*mut c_void, *const c_char) -> bool,
    pub animador_reproducir: extern "C" fn(*mut c_void) -> bool,
    pub animador_pausar: extern "C" fn(*mut c_void) -> bool,
    pub animador_reiniciar: extern "C" fn(*mut c_void) -> bool,
    pub esqueleto_reproducir_clip: extern "C" fn(*mut c_void, *const c_char, f32, bool) -> bool,
    pub esqueleto_fijar_velocidad: extern "C" fn(*mut c_void, f32) -> bool,
    pub esqueleto_pausar: extern "C" fn(*mut c_void) -> bool,
    pub esqueleto_reanudar: extern "C" fn(*mut c_void) -> bool,
    pub camara_fijar_fov: extern "C" fn(*mut c_void, f32) -> bool,
    pub camara_obtener_fov: extern "C" fn(*const c_void) -> f32,
    pub material_region_fijar_difuso: extern "C" fn(*mut c_void, *const c_char, f32, f32, f32) -> bool,
    pub material_region_fijar_emision: extern "C" fn(*mut c_void, *const c_char, f32, f32, f32) -> bool,
    pub terreno_obtener_altura: extern "C" fn(*const c_void, f32, f32) -> f32,
    pub terreno_obtener_normal: extern "C" fn(*const c_void, f32, f32, *mut f32, *mut f32, *mut f32) -> bool,
    pub terreno_es_hueco: extern "C" fn(*const c_void, f32, f32) -> bool,
    pub terreno_obtener_capa_dominante: extern "C" fn(*const c_void, f32, f32) -> c_int,
    pub sprite_fijar_textura: extern "C" fn(*mut c_void, *const c_char) -> bool,
    // v12 (runtime v28)
    pub anim_set_bool: extern "C" fn(*mut c_void, *const c_char, bool) -> bool,
    pub anim_set_int: extern "C" fn(*mut c_void, *const c_char, c_int) -> bool,
    pub anim_set_float: extern "C" fn(*mut c_void, *const c_char, f32) -> bool,
    pub anim_trigger: extern "C" fn(*mut c_void, *const c_char) -> bool,
    pub anim_estado_actual: extern "C" fn(*const c_void) -> *const c_char,
    // v13 (runtime v36)
    pub fijar_rotacion_euler: extern "C" fn(*mut c_void, f32, f32, f32),
    pub fijar_rotacion_cuaternion: extern "C" fn(*mut c_void, f32, f32, f32, f32),
    pub camara_fijar_near_plane: extern "C" fn(*mut c_void, f32) -> bool,
    pub camara_obtener_near_plane: extern "C" fn(*const c_void) -> f32,
    // v14 (runtime v37)
    pub modelo_fijar_capa_dibujo: extern "C" fn(*mut c_void, c_int) -> bool,
    pub modelo_obtener_capa_dibujo: extern "C" fn(*const c_void) -> c_int,
    pub camara_fijar_near_primer_plano: extern "C" fn(*mut c_void, f32) -> bool,
    pub camara_obtener_near_primer_plano: extern "C" fn(*const c_void) -> f32,
    pub camara_fijar_fov_primer_plano: extern "C" fn(*mut c_void, f32) -> bool,
    pub camara_obtener_fov_primer_plano: extern "C" fn(*const c_void) -> f32,
    // v15 (runtime v38)
    pub fijar_etiqueta: extern "C" fn(*mut c_void, *const c_char),
    pub rigid_body_fijar_activo: extern "C" fn(*mut c_void, bool) -> bool,
    pub rigid_body_esta_activo: extern "C" fn(*const c_void) -> bool,
    // v16 (runtime v39)
    pub posicion_global_x: extern "C" fn(*const c_void) -> f32,
    pub posicion_global_y: extern "C" fn(*const c_void) -> f32,
    pub posicion_global_z: extern "C" fn(*const c_void) -> f32,
    pub adelante_global: extern "C" fn(*const c_void, *mut f32, *mut f32, *mut f32),
    pub emisor_fijar_direccion: extern "C" fn(*mut c_void, f32, f32, f32) -> bool,
    pub socket_fijar_hueso: extern "C" fn(*mut c_void, *const c_char) -> bool,
    pub esqueleto_posicion_hueso: extern "C" fn(*const c_void, *const c_char, *mut f32, *mut f32, *mut f32) -> bool,
    // v17 (runtime v40)
    pub modelo_bounds_local: extern "C" fn(*const c_void, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32) -> bool,
    pub rigid_body_aplicar_impulso: extern "C" fn(*mut c_void, f32, f32, f32) -> bool,
    pub rigid_body_aplicar_impulso_en_punto: extern "C" fn(*mut c_void, f32, f32, f32, f32, f32, f32) -> bool,
    pub rigid_body_aplicar_torque: extern "C" fn(*mut c_void, f32, f32, f32) -> bool,
    pub rigid_body_fijar_velocidad_lineal: extern "C" fn(*mut c_void, f32, f32, f32) -> bool,
    pub rigid_body_obtener_velocidad_lineal: extern "C" fn(*const c_void, *mut f32, *mut f32, *mut f32) -> bool,
    pub rigid_body_fijar_velocidad_angular: extern "C" fn(*mut c_void, f32, f32, f32) -> bool,
    pub rigid_body_obtener_velocidad_angular: extern "C" fn(*const c_void, *mut f32, *mut f32, *mut f32) -> bool,
    // v18 (runtime v41)
    pub esqueleto_transform_hueso: extern "C" fn(*const c_void, *const c_char, *mut f32, *mut f32) -> bool,
    pub animador_fijar_ignorar_root_motion: extern "C" fn(*mut c_void, bool) -> bool,
    pub animador_ignora_root_motion: extern "C" fn(*const c_void) -> bool,
    pub animador_fijar_huesos_ocultos: extern "C" fn(*mut c_void, *const c_char) -> bool,
    pub animador_fijar_ocultar_huesos_en_sombras: extern "C" fn(*mut c_void, bool) -> bool,
    // v19 (runtime v45)
    pub material_fijar_opacidad: extern "C" fn(*mut c_void, f32) -> bool,
    pub material_fijar_modo_transparencia: extern "C" fn(*mut c_void, c_int, f32) -> bool,
    pub material_fijar_uv_offset: extern "C" fn(*mut c_void, f32, f32) -> bool,
    pub material_fijar_uv_scale: extern "C" fn(*mut c_void, f32, f32) -> bool,
    pub material_fijar_shader: extern "C" fn(*mut c_void, *const c_char, *const c_char) -> bool,
    pub material_region_fijar_opacidad: extern "C" fn(*mut c_void, *const c_char, f32) -> bool,
    pub material_region_fijar_uv_offset: extern "C" fn(*mut c_void, *const c_char, f32, f32) -> bool,
    pub material_region_fijar_uv_scale: extern "C" fn(*mut c_void, *const c_char, f32, f32) -> bool,
    pub modelo_cantidad_vertices: extern "C" fn(*const c_void) -> c_int,
    pub modelo_leer_vertices: extern "C" fn(*const c_void, *mut f32, c_int) -> c_int,
    pub modelo_actualizar_vertices: extern "C" fn(*mut c_void, *const f32, c_int, bool) -> bool,
    pub version: c_int,
}

#[repr(C)]
pub struct ScriptServices {
    pub reproducir_sonido: extern "C" fn(*const c_char, f32, bool) -> c_int,
    pub detener_sonido: extern "C" fn(c_int),
    pub objeto_por_nombre: extern "C" fn(*const c_char) -> *mut c_void,
    pub objeto_por_id: extern "C" fn(c_int) -> *mut c_void,
    pub objeto_por_etiqueta: extern "C" fn(*const c_char) -> *mut c_void,
    pub tecla_sostiene: extern "C" fn(*const c_char) -> bool,
    pub tecla_presionada: extern "C" fn(*const c_char) -> bool,
    pub tecla_soltada: extern "C" fn(*const c_char) -> bool,
    pub delta_mouse_x: extern "C" fn() -> f32,
    pub delta_mouse_y: extern "C" fn() -> f32,
    pub fijar_gravedad_global: extern "C" fn(f32, f32, f32),
    pub gravedad_global_x: extern "C" fn() -> f32,
    pub gravedad_global_y: extern "C" fn() -> f32,
    pub gravedad_global_z: extern "C" fn() -> f32,
    pub crear_objeto: extern "C" fn(*const c_char, *mut c_void) -> *mut c_void,
    pub destruir_objeto: extern "C" fn(*mut c_void) -> bool,
    pub clonar_objeto: extern "C" fn(*const c_void, *mut c_void) -> *mut c_void,
    pub agregar_collider_esfera: extern "C" fn(*mut c_void, f32) -> bool,
    pub agregar_collider_cubo: extern "C" fn(*mut c_void, f32) -> bool,
    pub agregar_rigid_body: extern "C" fn(*mut c_void, f32) -> bool,
    pub objeto_de_collider: extern "C" fn(*const c_void) -> *mut c_void,
    pub raycast: extern "C" fn(f32, f32, f32, f32, f32, f32, f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut *mut c_void) -> bool,
    pub punto_impacto_x: extern "C" fn() -> f32,
    pub punto_impacto_y: extern "C" fn() -> f32,
    pub punto_impacto_z: extern "C" fn() -> f32,
    pub normal_impacto_x: extern "C" fn() -> f32,
    pub normal_impacto_y: extern "C" fn() -> f32,
    pub normal_impacto_z: extern "C" fn() -> f32,
    pub distancia_impacto: extern "C" fn() -> f32,
    pub instanciar_prefab: extern "C" fn(*const c_char, *mut c_void) -> *mut c_void,
    pub listar_prefabs: extern "C" fn() -> *const *const c_char,
    pub interfaz_de_objeto: extern "C" fn(*const c_char) -> *mut c_void,
    pub interfaz_activa: extern "C" fn(*const c_void) -> bool,
    pub interfaz_establecer_activa: extern "C" fn(*mut c_void, bool),
    pub interfaz_establecer_estado: extern "C" fn(*mut c_void, *const c_char) -> bool,
    pub interfaz_establecer_valor: extern "C" fn(*mut c_void, *const c_char, *const c_char) -> bool,
    pub interfaz_valor: extern "C" fn(*mut c_void, *const c_char) -> *const c_char,
    pub reproducir_musica: extern "C" fn(*const c_char, f32, f32) -> bool,
    pub detener_musica: extern "C" fn(f32),
    pub volumen_musica: extern "C" fn(f32),
    pub interfaz_nativa_de_objeto: extern "C" fn(*const c_char) -> *mut c_void,
    pub interfaz_nativa_visible: extern "C" fn(*const c_void) -> bool,
    pub interfaz_nativa_establecer_visible: extern "C" fn(*mut c_void, bool),
    pub interfaz_nativa_establecer_texto: extern "C" fn(*mut c_void, *const c_char, *const c_char) -> bool,
    pub interfaz_nativa_establecer_visible_widget: extern "C" fn(*mut c_void, *const c_char, bool) -> bool,
    pub interfaz_nativa_boton_pulsado: extern "C" fn(*mut c_void, *const c_char) -> bool,
    pub boton_mouse_sostiene: extern "C" fn(c_int) -> bool,
    pub boton_mouse_presionado: extern "C" fn(c_int) -> bool,
    pub boton_mouse_soltado: extern "C" fn(c_int) -> bool,
    pub fijar_cursor_bloqueado: extern "C" fn(bool),
    pub cursor_bloqueado: extern "C" fn() -> bool,
    pub interfaz_nativa_establecer_tamano_widget: extern "C" fn(*mut c_void, *const c_char, f32, f32) -> bool,
    pub interfaz_nativa_establecer_color_widget: extern "C" fn(*mut c_void, *const c_char, f32, f32, f32, f32) -> bool,
    pub interfaz_nativa_establecer_posicion_widget: extern "C" fn(*mut c_void, *const c_char, f32, f32) -> bool,
    pub fijar_camara_activa: extern "C" fn(*mut c_void) -> bool,
    pub reproducir_sonido_en: extern "C" fn(*const c_char, f32, f32, f32, f32, bool) -> c_int,
    pub agregar_collider_caja: extern "C" fn(*mut c_void, f32, f32, f32) -> bool,
    pub interfaz_nativa_boton_sobre: extern "C" fn(*const c_void, *const c_char) -> bool,
    pub interfaz_nativa_establecer_textura_widget: extern "C" fn(*mut c_void, *const c_char, *const c_char) -> bool,
    pub red_iniciar_host: extern "C" fn(c_int, c_int) -> bool,
    pub red_conectar: extern "C" fn(*const c_char, c_int) -> bool,
    pub red_cerrar: extern "C" fn(),
    pub red_estado: extern "C" fn() -> c_int,
    pub red_mi_peer_id: extern "C" fn() -> c_int,
    pub red_cantidad_peers: extern "C" fn() -> c_int,
    pub red_enviar: extern "C" fn(c_int, *const c_void, c_int, bool) -> bool,
    // Bytes leidos, 0 sin mensajes, o -tam si el buffer no alcanza (el
    // mensaje queda en la cola).
    pub red_recibir: extern "C" fn(*mut c_int, *mut c_void, c_int) -> c_int,
    pub objetos_por_etiqueta: extern "C" fn(*const c_char, *mut *mut c_void, c_int) -> c_int,
    pub objetos_por_nombre: extern "C" fn(*const c_char, *mut *mut c_void, c_int) -> c_int,
    pub distancia_entre_objetos: extern "C" fn(*const c_void, *const c_void) -> f32,
    pub interfaz_nativa_listar_widgets: extern "C" fn(*const c_void) -> *const c_char,
    // v16: Input Actions
    pub accion_activa: extern "C" fn(*const c_char) -> bool,
    pub accion_presionada: extern "C" fn(*const c_char) -> bool,
    pub accion_soltada: extern "C" fn(*const c_char) -> bool,
    pub accion_valor: extern "C" fn(*const c_char) -> f32,
    pub accion_eje2d: extern "C" fn(*const c_char, *mut f32, *mut f32),
    pub accion_definir: extern "C" fn(*const c_char, c_int) -> bool,
    pub accion_agregar_binding: extern "C" fn(*const c_char, *const c_char, *const c_char, f32, c_int) -> bool,
    pub accion_reemplazar_bindings: extern "C" fn(*const c_char, *const c_char, *const c_char) -> bool,
    pub accion_ultima_tecla_presionada: extern "C" fn() -> *const c_char,
    pub accion_listar_json: extern "C" fn() -> *const c_char,
    pub accion_guardar_perfil: extern "C" fn(*const c_char) -> bool,
    pub accion_restablecer: extern "C" fn() -> bool,
    // v17: InterfazGrafica unificada
    pub interfaz_grafica_de_objeto: extern "C" fn(*const c_char) -> *mut c_void,
    pub interfaz_capa_activa: extern "C" fn(*const c_void, *const c_char) -> bool,
    pub interfaz_capa_establecer_activa: extern "C" fn(*mut c_void, *const c_char, bool) -> bool,
    pub interfaz_estado_fijar: extern "C" fn(*mut c_void, *const c_char, *const c_char) -> bool,
    pub interfaz_estado_leer: extern "C" fn(*const c_void, *const c_char) -> *const c_char,
    pub interfaz_capa_boton_pulsado: extern "C" fn(*const c_void, *const c_char, *const c_char) -> bool,
    pub cargar_escena: extern "C" fn(*const c_char) -> bool,
    pub escena_actual: extern "C" fn() -> *const c_char,
    pub cantidad_escenas: extern "C" fn() -> c_int,
    pub nombre_escena: extern "C" fn(c_int) -> *const c_char,
    // v19: propiedades de la escena abierta
    pub luz_ambiente: extern "C" fn(c_int) -> f32,
    pub fijar_luz_ambiente: extern "C" fn(f32, f32, f32),
    pub niebla_activa: extern "C" fn() -> bool,
    pub fijar_niebla_activa: extern "C" fn(bool),
    pub color_niebla: extern "C" fn(c_int) -> f32,
    pub fijar_color_niebla: extern "C" fn(f32, f32, f32),
    pub niebla_inicio: extern "C" fn() -> f32,
    pub niebla_fin: extern "C" fn() -> f32,
    pub fijar_distancia_niebla: extern "C" fn(f32, f32),
    // v20: tareas en segundo plano (ver Tareas).
    pub tarea_en_segundo_plano: extern "C" fn(FuncionTarea, FuncionTarea, FuncionTarea, *mut c_void) -> c_int,
    pub tarea_en_hilo_principal: extern "C" fn(FuncionTarea, FuncionTarea, *mut c_void) -> c_int,
    pub tarea_despues: extern "C" fn(f32, FuncionTarea, FuncionTarea, *mut c_void) -> c_int,
    pub tarea_cancelar: extern "C" fn(c_int) -> bool,
    pub tarea_cancelada: extern "C" fn() -> bool,
    pub es_hilo_principal: extern "C" fn() -> bool,
    // v21: red para partidas (ver Red).
    pub red_iniciar_servidor: extern "C" fn(c_int, c_int, *const c_char, u32, *const c_char, bool) -> bool,
    pub red_conectar_a: extern "C" fn(*const c_char, c_int, *const c_char, *const c_char, u32) -> bool,
    pub red_expulsar: extern "C" fn(c_int) -> bool,
    pub red_jugadores: extern "C" fn(*mut c_int, c_int) -> c_int,
    pub red_ping: extern "C" fn(c_int) -> f32,
    pub red_perdida: extern "C" fn(c_int) -> f32,
    pub red_ultimo_motivo: extern "C" fn() -> c_int,
    pub red_enviar_mensaje: extern "C" fn(c_int, *const c_char, *const c_void, c_int, c_int) -> bool,
    pub red_recibir_mensaje: extern "C" fn(*mut c_int, *mut c_char, c_int, *mut c_int, *mut c_void, c_int, *mut c_int) -> c_int,
    pub red_suscribir: extern "C" fn(c_int, *const c_char, OyenteRedC, FuncionTarea, *mut c_void) -> c_int,
    pub red_desuscribir: extern "C" fn(c_int) -> bool,
    // v22: escenas y datos de la partida (ver Escenas y Partida).
    pub cargar_escena_indice: extern "C" fn(c_int) -> bool,
    pub recargar_escena: extern "C" fn() -> bool,
    pub escena_actual_id: extern "C" fn() -> *const c_char,
    pub escena_actual_indice: extern "C" fn() -> c_int,
    pub existe_escena: extern "C" fn(*const c_char) -> bool,
    pub escena_suscribir: extern "C" fn(c_int, OyenteEscenaC, FuncionTarea, *mut c_void) -> c_int,
    pub escena_desuscribir: extern "C" fn(c_int) -> bool,
    pub red_cambiar_escena_para_todos: extern "C" fn(*const c_char) -> bool,
    pub partida_fijar_numero: extern "C" fn(*const c_char, f64) -> bool,
    pub partida_fijar_texto: extern "C" fn(*const c_char, *const c_char) -> bool,
    pub partida_fijar_logico: extern "C" fn(*const c_char, bool) -> bool,
    pub partida_fijar_json: extern "C" fn(*const c_char, *const c_char) -> bool,
    pub partida_tipo: extern "C" fn(*const c_char) -> c_int,
    pub partida_numero: extern "C" fn(*const c_char, f64) -> f64,
    pub partida_texto: extern "C" fn(*const c_char) -> *const c_char,
    pub partida_logico: extern "C" fn(*const c_char, bool) -> bool,
    pub partida_json: extern "C" fn(*const c_char) -> *const c_char,
    pub partida_borrar: extern "C" fn(*const c_char) -> bool,
    pub partida_limpiar: extern "C" fn(),
    pub partida_cantidad: extern "C" fn() -> c_int,
    pub partida_clave: extern "C" fn(c_int) -> *const c_char,
    pub partida_guardar: extern "C" fn(*const c_char) -> bool,
    pub partida_cargar: extern "C" fn(*const c_char) -> bool,
    // v23: transferencia y persistencia de instancias entre escenas.
    pub llevar_objeto_a_escena: extern "C" fn(*mut c_void) -> bool,
    pub mantener_objeto_entre_escenas: extern "C" fn(*mut c_void, bool) -> bool,
    pub es_objeto_persistente: extern "C" fn(*const c_void) -> bool,
    // v24: sistema global de eventos y colisiones.
    pub evento_suscribir: extern "C" fn(
        *const c_void,
        extern "C" fn(*mut c_void, *const c_void),
        Option<extern "C" fn(*mut c_void)>,
        *mut c_void,
    ) -> i64,
    pub evento_desuscribir: extern "C" fn(i64) -> bool,
    pub evento_publicar: extern "C" fn(*const c_char, *const c_char, *mut c_void) -> bool,
    pub evento_es_del_motor: extern "C" fn(*const c_char) -> bool,
    pub evento_cantidad_suscriptores: extern "C" fn(*const c_char) -> c_int,
    pub objeto_valido: extern "C" fn(*const c_void) -> bool,
    // v25: boton mantenido en UI nativa y capas.
    pub interfaz_nativa_boton_sostiene: extern "C" fn(*const c_void, *const c_char) -> bool,
    pub interfaz_capa_boton_sostiene:
        extern "C" fn(*const c_void, *const c_char, *const c_char) -> bool,
    pub interfaz_capa_boton_sobre:
        extern "C" fn(*const c_void, *const c_char, *const c_char) -> bool,
    // v26: musica con bucle/estado, busqueda activa, persistencia unica,
    // guardado portable de usuario y boton sostenido global.
    pub reproducir_musica_bucle: extern "C" fn(*const c_char, f32, f32, bool) -> bool,
    pub musica_actual: extern "C" fn() -> *const c_char,
    pub musica_sonando: extern "C" fn() -> bool,
    pub objeto_activo_por_nombre: extern "C" fn(*const c_char) -> *mut c_void,
    pub mantener_objeto_unico_entre_escenas: extern "C" fn(*mut c_void, *const c_char) -> bool,
    pub directorio_guardado: extern "C" fn() -> *const c_char,
    pub partida_guardar_en_usuario: extern "C" fn(*const c_char) -> bool,
    pub partida_cargar_de_usuario: extern "C" fn(*const c_char) -> bool,
    pub partida_guardar_en_usuario_asincrono: extern "C" fn(
        *const c_char,
        Option<extern "C" fn(*mut c_void, bool)>,
        Option<extern "C" fn(*mut c_void)>,
        *mut c_void,
    ) -> c_int,
    pub interfaz_nativa_algun_boton_sostenido: extern "C" fn(*const c_void) -> bool,
    pub interfaz_capa_algun_boton_sostenido: extern "C" fn(*const c_void, *const c_char) -> bool,
    // v27: mantenerUnico cross-scene, guardado/carga parcial por prefijo/mezcla y oyentes reactivos.
    pub mantener_objeto_unico_entre_escenas_opciones:
        extern "C" fn(*mut c_void, *const c_char, bool) -> bool,
    pub partida_guardar_en_usuario_por_prefijo:
        extern "C" fn(*const c_char, *const c_char) -> bool,
    pub partida_guardar_en_usuario_por_prefijo_asincrono: extern "C" fn(
        *const c_char,
        *const c_char,
        Option<extern "C" fn(*mut c_void, bool)>,
        Option<extern "C" fn(*mut c_void)>,
        *mut c_void,
    ) -> c_int,
    pub partida_cargar_de_usuario_opciones: extern "C" fn(*const c_char, bool) -> bool,
    pub partida_suscribir_cambio: extern "C" fn(
        *const c_char,
        bool,
        extern "C" fn(*mut c_void, *const c_char),
        Option<extern "C" fn(*mut c_void)>,
        *mut c_void,
    ) -> u64,
    pub partida_desuscribir_cambio: extern "C" fn(u64) -> bool,
    // v28: efectos de pantalla (postproceso).
    pub fijar_efecto_pantalla: extern "C" fn(*const c_char, f32, f32) -> bool,
    pub efecto_pantalla: extern "C" fn(*const c_char) -> f32,
    pub fijar_parametro_efecto_pantalla: extern "C" fn(*const c_char, c_int, f32) -> bool,
    pub quitar_efectos_pantalla: extern "C" fn(),
    // v29: capas de colision, cuerpos dormidos y calidad.
    pub raycast_capas: extern "C" fn(f32, f32, f32, f32, f32, f32, f32, u32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut *mut c_void) -> bool,
    pub mascara_de_capa: extern "C" fn(*const c_char) -> u32,
    pub cuerpo_dormido: extern "C" fn(*const c_void) -> bool,
    pub despertar_cuerpo: extern "C" fn(*mut c_void) -> bool,
    pub calidad_perfil: extern "C" fn() -> *const c_char,
    pub calidad_fijar_perfil: extern "C" fn(*const c_char) -> bool,
    // v30 (runtime v38)
    pub raycast_ignorando: extern "C" fn(f32, f32, f32, f32, f32, f32, f32, u32, *const c_void, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut f32, *mut *mut c_void) -> bool,
    // v31 (runtime v39)
    pub nav_hornear: extern "C" fn(f32, f32, f32, f32, f32) -> bool,
    pub nav_buscar_camino: extern "C" fn(f32, f32, f32, f32, f32, f32, *mut f32, c_int) -> c_int,
    // v32 (runtime v42)
    pub volumen_efectos: extern "C" fn(f32),
    pub fijar_volumen_sonido: extern "C" fn(c_int, f32),
    pub fijar_posicion_sonido: extern "C" fn(c_int, f32, f32, f32),
    pub fijar_atenuacion_sonido: extern "C" fn(c_int, f32, f32, f32),
    pub reproducir_sonido_en_con_atenuacion: extern "C" fn(*const c_char, f32, f32, f32, f32, bool, f32, f32, f32) -> c_int,
    pub cerrar_juego: extern "C" fn(),
    pub ventana_ancho: extern "C" fn() -> c_int,
    pub ventana_alto: extern "C" fn() -> c_int,
    pub ventana_fijar_resolucion: extern "C" fn(c_int, c_int) -> bool,
    pub ventana_pantalla_completa: extern "C" fn() -> bool,
    pub ventana_fijar_pantalla_completa: extern "C" fn(bool) -> bool,
    pub ventana_vsync: extern "C" fn() -> bool,
    pub ventana_fijar_vsync: extern "C" fn(bool) -> bool,
    pub fijar_escala_tiempo: extern "C" fn(f32),
    pub escala_tiempo: extern "C" fn() -> f32,
    pub delta_time_sin_escala: extern "C" fn() -> f32,
    pub cantidad_objetos_por_etiqueta: extern "C" fn(*const c_char) -> c_int,
    pub cantidad_objetos_por_nombre: extern "C" fn(*const c_char) -> c_int,
    pub interfaz_nativa_establecer_alfa_grupo: extern "C" fn(*mut c_void, *const c_char, f32) -> bool,
    pub interfaz_nativa_alfa_grupo: extern "C" fn(*const c_void, *const c_char) -> f32,
    pub interfaz_nativa_valor: extern "C" fn(*const c_void, *const c_char) -> f32,
    pub interfaz_nativa_fijar_valor: extern "C" fn(*mut c_void, *const c_char, f32) -> bool,
    pub interfaz_nativa_marcado: extern "C" fn(*const c_void, *const c_char) -> bool,
    pub interfaz_nativa_fijar_marcado: extern "C" fn(*mut c_void, *const c_char, bool) -> bool,
    pub interfaz_nativa_indice_seleccionado: extern "C" fn(*const c_void, *const c_char) -> c_int,
    pub interfaz_nativa_fijar_indice_seleccionado: extern "C" fn(*mut c_void, *const c_char, c_int) -> bool,
    pub interfaz_nativa_fijar_opciones: extern "C" fn(*mut c_void, *const c_char, *const c_char) -> bool,
    pub interfaz_nativa_valor_cambio: extern "C" fn(*const c_void, *const c_char) -> bool,
    pub pantalla_carga_fijar_activa: extern "C" fn(bool),
    pub pantalla_carga_fijar_imagen: extern "C" fn(*const c_char),
    pub pantalla_carga_fijar_texto: extern "C" fn(*const c_char),
    pub pantalla_carga_fijar_color_fondo: extern "C" fn(f32, f32, f32, f32),
    pub pantalla_carga_visible: extern "C" fn() -> bool,
    pub version: c_int,
}

#[derive(Clone, Copy, Debug, Default)]
pub struct Vec3 {
    pub x: f32,
    pub y: f32,
    pub z: f32,
}

#[derive(Clone, Copy)]
pub struct Entidad {
    api: *const ApiScriptGameObject,
    ptr: *mut c_void,
}

impl Entidad {
    pub fn valida(&self) -> bool { !self.api.is_null() && !self.ptr.is_null() }

    pub fn nombre(&self) -> String {
        if !self.valida() { return String::new(); }
        unsafe {
            let p = ((*self.api).nombre)(self.ptr);
            if p.is_null() { String::new() } else { CStr::from_ptr(p).to_string_lossy().into_owned() }
        }
    }

    pub fn posicion(&self) -> Vec3 {
        if !self.valida() { return Vec3::default(); }
        unsafe {
            Vec3 {
                x: ((*self.api).posicion_x)(self.ptr),
                y: ((*self.api).posicion_y)(self.ptr),
                z: ((*self.api).posicion_z)(self.ptr),
            }
        }
    }

    pub fn fijar_posicion(&self, x: f32, y: f32, z: f32) {
        if self.valida() {
            unsafe { ((*self.api).fijar_posicion)(self.ptr, x, y, z); }
        }
    }

    pub fn trasladar(&self, dx: f32, dy: f32, dz: f32) {
        let p = self.posicion();
        self.fijar_posicion(p.x + dx, p.y + dy, p.z + dz);
    }

    pub fn fijar_escala(&self, x: f32, y: f32, z: f32) {
        if self.valida() {
            unsafe { ((*self.api).fijar_escala)(self.ptr, x, y, z); }
        }
    }

    pub fn fijar_velocidad_horizontal(&self, vx: f32, vz: f32) -> bool {
        if !self.valida() { return false; }
        unsafe { ((*self.api).fijar_velocidad_horizontal)(self.ptr, vx, vz) }
    }

    pub fn saltar(&self, velocidad: f32) -> bool {
        if !self.valida() { return false; }
        unsafe { ((*self.api).saltar)(self.ptr, velocidad) }
    }
}

#[derive(Clone, Copy)]
pub struct Input {
    srv: *const ScriptServices,
}

impl Input {
    pub fn sostiene(&self, tecla: &str) -> bool {
        if self.srv.is_null() { return false; }
        let Ok(c) = CString::new(tecla) else { return false; };
        unsafe { ((*self.srv).tecla_sostiene)(c.as_ptr()) }
    }

    pub fn accion_activa(&self, nombre: &str) -> bool {
        if self.srv.is_null() { return false; }
        let Ok(c) = CString::new(nombre) else { return false; };
        unsafe { ((*self.srv).accion_activa)(c.as_ptr()) }
    }

    pub fn accion_presionada(&self, nombre: &str) -> bool {
        if self.srv.is_null() { return false; }
        let Ok(c) = CString::new(nombre) else { return false; };
        unsafe { ((*self.srv).accion_presionada)(c.as_ptr()) }
    }

    pub fn accion_valor(&self, nombre: &str) -> f32 {
        if self.srv.is_null() { return 0.0; }
        let Ok(c) = CString::new(nombre) else { return 0.0; };
        unsafe { ((*self.srv).accion_valor)(c.as_ptr()) }
    }

    pub fn eje2d(&self, nombre: &str) -> (f32, f32) {
        if self.srv.is_null() { return (0.0, 0.0); }
        let Ok(c) = CString::new(nombre) else { return (0.0, 0.0); };
        let mut x = 0.0f32;
        let mut y = 0.0f32;
        unsafe { ((*self.srv).accion_eje2d)(c.as_ptr(), &mut x, &mut y); }
        (x, y)
    }
}

#[derive(Clone, Copy)]
pub struct Escenas {
    srv: *const ScriptServices,
}

impl Escenas {
    fn disponible(&self) -> bool {
        !self.srv.is_null() && unsafe { (*self.srv).version } >= 18
    }

    fn texto(p: *const c_char) -> String {
        if p.is_null() { String::new() } else { unsafe { CStr::from_ptr(p).to_string_lossy().into_owned() } }
    }

    /// Pasa a la escena con ese nombre al terminar el frame.
    pub fn cargar(&self, nombre: &str) -> bool {
        if !self.disponible() { return false; }
        let Ok(c) = CString::new(nombre) else { return false; };
        unsafe { ((*self.srv).cargar_escena)(c.as_ptr()) }
    }

    pub fn actual(&self) -> String {
        if !self.disponible() { return String::new(); }
        Self::texto(unsafe { ((*self.srv).escena_actual)() })
    }

    pub fn cantidad(&self) -> i32 {
        if !self.disponible() { return 0; }
        unsafe { ((*self.srv).cantidad_escenas)() }
    }

    pub fn nombre(&self, indice: i32) -> String {
        if !self.disponible() { return String::new(); }
        Self::texto(unsafe { ((*self.srv).nombre_escena)(indice) })
    }

    fn v22(&self) -> bool {
        !self.srv.is_null() && unsafe { (*self.srv).version } >= 22
    }

    fn v23(&self) -> bool {
        !self.srv.is_null() && unsafe { (*self.srv).version } >= 23
    }

    fn v26(&self) -> bool {
        !self.srv.is_null() && unsafe { (*self.srv).version } >= 26
    }

    /// Marca una instancia (y sus hijos) para llevarla en el proximo cambio de escena.
    pub fn llevar(&self, entidad: Entidad) -> bool {
        self.v23() && entidad.valida() && unsafe { ((*self.srv).llevar_objeto_a_escena)(entidad.ptr) }
    }

    /// Pasa a la escena llevando la instancia indicada (y sus hijos).
    pub fn cargar_con(&self, nombre: &str, entidad: Entidad) -> bool {
        self.llevar(entidad) && self.cargar(nombre)
    }

    /// Pasa a la escena por indice llevando la instancia indicada (y sus hijos).
    pub fn cargar_indice_con(&self, indice: i32, entidad: Entidad) -> bool {
        self.llevar(entidad) && self.cargar_indice(indice)
    }

    /// Marca o desmarca una instancia para que sobreviva a todos los cambios de escena.
    pub fn mantener_entre_escenas(&self, entidad: Entidad, mantener: bool) -> bool {
        self.v23() && entidad.valida() &&
            unsafe { ((*self.srv).mantener_objeto_entre_escenas)(entidad.ptr, mantener) }
    }

    /// Marca una instancia persistente con clave unica.
    pub fn mantener_unico(&self, entidad: Entidad, clave: &str) -> bool {
        self.mantener_unico_con_opciones(entidad, clave, false)
    }

    /// Marca una instancia persistente con clave unica; con
    /// `reemplazar_copias_por_nombre = true` descarta copias con el mismo nombre
    /// en cualquier escena destino antes de restaurar la instancia persistente.
    pub fn mantener_unico_con_opciones(
        &self,
        entidad: Entidad,
        clave: &str,
        reemplazar_copias_por_nombre: bool,
    ) -> bool {
        if !entidad.valida() || clave.is_empty() || self.srv.is_null() { return false; }
        let c = cadena(clave);
        unsafe {
            if (*self.srv).version >= 27 {
                ((*self.srv).mantener_objeto_unico_entre_escenas_opciones)(
                    entidad.ptr, c.as_ptr(), reemplazar_copias_por_nombre,
                )
            } else if !reemplazar_copias_por_nombre && (*self.srv).version >= 26 {
                ((*self.srv).mantener_objeto_unico_entre_escenas)(entidad.ptr, c.as_ptr())
            } else {
                false
            }
        }
    }

    pub fn es_persistente(&self, entidad: Entidad) -> bool {
        self.v23() && entidad.valida() &&
            unsafe { ((*self.srv).es_objeto_persistente)(entidad.ptr) }
    }

    /// Como `cargar`, por posicion en la lista de escenas del proyecto. Solo
    /// vale el primer pedido de cada frame.
    pub fn cargar_indice(&self, indice: i32) -> bool {
        self.v22() && unsafe { ((*self.srv).cargar_escena_indice)(indice) }
    }

    /// Vuelve a cargar la escena abierta desde el principio.
    pub fn recargar(&self) -> bool {
        self.v22() && unsafe { ((*self.srv).recargar_escena)() }
    }

    pub fn actual_id(&self) -> String {
        if !self.v22() { return String::new(); }
        Self::texto(unsafe { ((*self.srv).escena_actual_id)() })
    }

    /// Posicion de la escena abierta (-1 sin escenas).
    pub fn actual_indice(&self) -> i32 {
        if !self.v22() { return -1; }
        unsafe { ((*self.srv).escena_actual_indice)() }
    }

    pub fn existe(&self, nombre_o_id: &str) -> bool {
        if !self.v22() { return false; }
        let c = cadena(nombre_o_id);
        unsafe { ((*self.srv).existe_escena)(c.as_ptr()) }
    }

    fn suscribir(&self, aviso: i32, f: OyenteEscena) -> i32 {
        if !self.v22() { return 0; }
        let d = Box::into_raw(Box::new(f)) as *mut c_void;
        unsafe {
            ((*self.srv).escena_suscribir)(aviso, Some(llamar_oyente_escena),
                                           Some(liberar_oyente_escena), d)
        }
    }

    /// La escena nueva esta abierta y todos sus scripts pasaron por
    /// `iniciar` (tambien al entrar en Play): (escena, anterior). anterior es
    /// "" al entrar en Play. El oyente es de este script y se quita solo.
    pub fn al_cargar_escena<F: FnMut(&str, &str) + 'static>(&self, f: F) -> i32 {
        self.suscribir(1, Box::new(f))
    }

    /// Se deja la escena, antes de detener sus scripts: (escena, siguiente).
    pub fn al_descargar_escena<F: FnMut(&str, &str) + 'static>(&self, f: F) -> i32 {
        self.suscribir(2, Box::new(f))
    }

    pub fn quitar_oyente(&self, id: i32) -> bool {
        self.v22() && unsafe { ((*self.srv).escena_desuscribir)(id) }
    }

    /// Luz ambiente de la escena abierta (colores de 0 a 1).
    pub fn luz_ambiente(&self) -> Vec3 {
        if !self.disponible() { return Vec3::default(); }
        let f = unsafe { (*self.srv).luz_ambiente };
        Vec3 { x: f(0), y: f(1), z: f(2) }
    }

    pub fn fijar_luz_ambiente(&self, r: f32, g: f32, b: f32) {
        if self.disponible() { unsafe { ((*self.srv).fijar_luz_ambiente)(r, g, b) } }
    }

    pub fn niebla_activa(&self) -> bool {
        self.disponible() && unsafe { ((*self.srv).niebla_activa)() }
    }

    pub fn fijar_niebla_activa(&self, activa: bool) {
        if self.disponible() { unsafe { ((*self.srv).fijar_niebla_activa)(activa) } }
    }

    pub fn color_niebla(&self) -> Vec3 {
        if !self.disponible() { return Vec3::default(); }
        let f = unsafe { (*self.srv).color_niebla };
        Vec3 { x: f(0), y: f(1), z: f(2) }
    }

    pub fn fijar_color_niebla(&self, r: f32, g: f32, b: f32) {
        if self.disponible() { unsafe { ((*self.srv).fijar_color_niebla)(r, g, b) } }
    }

    /// Distancias a la camara: donde empieza la niebla y donde ya tapa todo.
    pub fn distancia_niebla(&self) -> (f32, f32) {
        if !self.disponible() { return (0.0, 0.0); }
        unsafe { (((*self.srv).niebla_inicio)(), ((*self.srv).niebla_fin)()) }
    }

    pub fn fijar_distancia_niebla(&self, inicio: f32, fin: f32) {
        if self.disponible() { unsafe { ((*self.srv).fijar_distancia_niebla)(inicio, fin) } }
    }
}

pub type FuncionTarea = Option<extern "C" fn(*mut c_void)>;

// --- Escenas y partida (v22) --------------------------------------------------

#[repr(C)]
pub struct AvisoEscenaC {
    pub aviso: c_int,
    pub escena: *const c_char,
    pub otra: *const c_char,
}

pub type OyenteEscenaC = Option<extern "C" fn(*mut c_void, *const AvisoEscenaC)>;

type OyenteEscena = Box<dyn FnMut(&str, &str)>;

extern "C" fn llamar_oyente_escena(d: *mut c_void, a: *const AvisoEscenaC) {
    if d.is_null() || a.is_null() { return; }
    let f = unsafe { &mut *(d as *mut OyenteEscena) };
    let a = unsafe { &*a };
    let escena = texto_c(a.escena);
    let otra = texto_c(a.otra);
    if std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| f(&escena, &otra))).is_err() {
        eprintln!("[escenas] un oyente de escena de Rust entro en panico");
    }
}

extern "C" fn liberar_oyente_escena(d: *mut c_void) {
    drop(unsafe { Box::from_raw(d as *mut OyenteEscena) });
}

/// Que hay guardado en una clave de la partida.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum TipoDato {
    Ninguno = 0,
    Numero = 1,
    Texto = 2,
    Logico = 3,
    /// Una lista o un objeto.
    Json = 4,
}

/// Datos de la partida: pasan de una escena a otra y sobreviven a las
/// recargas de scripts; se borran al detener el juego. Claves de 1 a 256
/// letras. Todo desde el hilo principal.
///
/// ```ignore
/// let partida = ctx.partida();
/// partida.fijar_numero("vidas", 3.0);
/// let vidas = partida.numero("vidas", 3.0) as i32;
/// partida.guardar("partidas/ranura1.json");
/// ```
pub struct Partida {
    srv: *const ScriptServices,
}

impl Partida {
    fn disponible(&self) -> bool {
        !self.srv.is_null() && unsafe { (*self.srv).version } >= 22
    }

    pub fn fijar_numero(&self, clave: &str, valor: f64) -> bool {
        if !self.disponible() { return false; }
        let c = cadena(clave);
        unsafe { ((*self.srv).partida_fijar_numero)(c.as_ptr(), valor) }
    }
    pub fn fijar_texto(&self, clave: &str, valor: &str) -> bool {
        if !self.disponible() { return false; }
        let (c, v) = (cadena(clave), cadena(valor));
        unsafe { ((*self.srv).partida_fijar_texto)(c.as_ptr(), v.as_ptr()) }
    }
    pub fn fijar_logico(&self, clave: &str, valor: bool) -> bool {
        if !self.disponible() { return false; }
        let c = cadena(clave);
        unsafe { ((*self.srv).partida_fijar_logico)(c.as_ptr(), valor) }
    }
    /// false si `json` no es JSON valido.
    pub fn fijar_json(&self, clave: &str, json: &str) -> bool {
        if !self.disponible() { return false; }
        let (c, j) = (cadena(clave), cadena(json));
        unsafe { ((*self.srv).partida_fijar_json)(c.as_ptr(), j.as_ptr()) }
    }

    pub fn tipo(&self, clave: &str) -> TipoDato {
        if !self.disponible() { return TipoDato::Ninguno; }
        let c = cadena(clave);
        match unsafe { ((*self.srv).partida_tipo)(c.as_ptr()) } {
            1 => TipoDato::Numero,
            2 => TipoDato::Texto,
            3 => TipoDato::Logico,
            4 => TipoDato::Json,
            _ => TipoDato::Ninguno,
        }
    }
    pub fn existe(&self, clave: &str) -> bool { self.tipo(clave) != TipoDato::Ninguno }

    /// Sin la clave, o de otro tipo: `por_defecto`.
    pub fn numero(&self, clave: &str, por_defecto: f64) -> f64 {
        if !self.disponible() { return por_defecto; }
        let c = cadena(clave);
        unsafe { ((*self.srv).partida_numero)(c.as_ptr(), por_defecto) }
    }
    /// None sin la clave o si no es texto.
    pub fn texto(&self, clave: &str) -> Option<String> {
        if !self.disponible() { return None; }
        let c = cadena(clave);
        let p = unsafe { ((*self.srv).partida_texto)(c.as_ptr()) };
        if p.is_null() { None } else { Some(texto_c(p)) }
    }
    pub fn logico(&self, clave: &str, por_defecto: bool) -> bool {
        if !self.disponible() { return por_defecto; }
        let c = cadena(clave);
        unsafe { ((*self.srv).partida_logico)(c.as_ptr(), por_defecto) }
    }
    /// Cualquier valor como JSON; None sin la clave.
    pub fn json(&self, clave: &str) -> Option<String> {
        if !self.disponible() { return None; }
        let c = cadena(clave);
        let p = unsafe { ((*self.srv).partida_json)(c.as_ptr()) };
        if p.is_null() { None } else { Some(texto_c(p)) }
    }

    pub fn borrar(&self, clave: &str) -> bool {
        if !self.disponible() { return false; }
        let c = cadena(clave);
        unsafe { ((*self.srv).partida_borrar)(c.as_ptr()) }
    }
    pub fn limpiar(&self) {
        if self.disponible() { unsafe { ((*self.srv).partida_limpiar)() } }
    }
    pub fn cantidad(&self) -> i32 {
        if !self.disponible() { return 0; }
        unsafe { ((*self.srv).partida_cantidad)() }
    }
    /// En orden alfabetico.
    pub fn claves(&self) -> Vec<String> {
        (0..self.cantidad())
            .map(|i| texto_c(unsafe { ((*self.srv).partida_clave)(i) }))
            .collect()
    }

    /// Todo a un archivo JSON (relativo a la carpeta del juego) y de vuelta.
    /// `cargar` reemplaza todo y, si falla, no cambia nada.
    pub fn guardar(&self, ruta: &str) -> bool {
        if !self.disponible() { return false; }
        let r = cadena(ruta);
        unsafe { ((*self.srv).partida_guardar)(r.as_ptr()) }
    }
    pub fn cargar(&self, ruta: &str) -> bool {
        if !self.disponible() { return false; }
        let r = cadena(ruta);
        unsafe { ((*self.srv).partida_cargar)(r.as_ptr()) }
    }
    pub fn directorio_guardado(&self) -> String {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 26 { return String::new(); }
        texto_c(unsafe { ((*self.srv).directorio_guardado)() })
    }
    pub fn guardar_en_usuario(&self, nombre_archivo_relativo: &str) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 26 { return false; }
        let r = cadena(nombre_archivo_relativo);
        unsafe { ((*self.srv).partida_guardar_en_usuario)(r.as_ptr()) }
    }
    pub fn cargar_de_usuario(&self, nombre_archivo_relativo: &str) -> bool {
        self.cargar_de_usuario_con_opciones(nombre_archivo_relativo, false)
    }
    pub fn guardar_en_usuario_por_prefijo(&self, nombre_archivo_relativo: &str, prefijo: &str) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 27 { return false; }
        let (r, p) = (cadena(nombre_archivo_relativo), cadena(prefijo));
        unsafe { ((*self.srv).partida_guardar_en_usuario_por_prefijo)(r.as_ptr(), p.as_ptr()) }
    }
    pub fn cargar_de_usuario_con_opciones(&self, nombre_archivo_relativo: &str, mezclar: bool) -> bool {
        if self.srv.is_null() { return false; }
        let r = cadena(nombre_archivo_relativo);
        unsafe {
            if (*self.srv).version >= 27 {
                ((*self.srv).partida_cargar_de_usuario_opciones)(r.as_ptr(), mezclar)
            } else if !mezclar && (*self.srv).version >= 26 {
                ((*self.srv).partida_cargar_de_usuario)(r.as_ptr())
            } else {
                false
            }
        }
    }
    pub fn al_cambiar<F: FnMut(&str) + 'static>(&self, clave: &str, f: F) -> u64 {
        self.suscribir_cambio(clave, false, Box::new(f))
    }
    pub fn al_cambiar_prefijo<F: FnMut(&str) + 'static>(&self, prefijo: &str, f: F) -> u64 {
        self.suscribir_cambio(prefijo, true, Box::new(f))
    }
    pub fn desuscribir_cambio(&self, id: u64) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 27 || id == 0 { return false; }
        unsafe { ((*self.srv).partida_desuscribir_cambio)(id) }
    }
    fn suscribir_cambio(&self, patron: &str, es_prefijo: bool, f: Box<dyn FnMut(&str)>) -> u64 {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 27 { return 0; }
        extern "C" fn llamar(d: *mut c_void, clave: *const c_char) {
            let f = unsafe { &mut *(d as *mut Box<dyn FnMut(&str)>) };
            let c = texto_c(clave);
            let _ = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| f(&c)));
        }
        extern "C" fn liberar(d: *mut c_void) {
            drop(unsafe { Box::from_raw(d as *mut Box<dyn FnMut(&str)>) });
        }
        let p = cadena(patron);
        let d = Box::into_raw(Box::new(f)) as *mut c_void;
        unsafe {
            ((*self.srv).partida_suscribir_cambio)(p.as_ptr(), es_prefijo, llamar, Some(liberar), d)
        }
    }
}

/// Tareas del script: trabajo en otro hilo, vuelta al hilo principal y
/// esperas. Todo lo pedido es de este script y se cancela al detenerlo,
/// recargarlo o cambiar de escena. En el trabajo no se usan Entidad, Input
/// ni Escenas (no hacen nada): se calcula y el resultado llega a
/// `al_terminar`, que corre en el hilo principal.
///
/// ```ignore
/// let ruta_objetivo = objetivo;
/// ctx.tareas().en_segundo_plano(move || buscar_camino(ruta_objetivo),
///                               move |ruta| println!("{} pasos", ruta.len()));
/// ```
#[derive(Clone, Copy)]
pub struct Tareas {
    srv: *const ScriptServices,
}

// La tabla es del motor y vive mientras corre el juego; las funciones de
// tareas se pueden llamar desde cualquier hilo.
unsafe impl Send for Tareas {}
unsafe impl Sync for Tareas {}

struct EstadoTarea<T, F, G> {
    trabajo: Option<F>,
    resultado: Option<T>,
    al_terminar: Option<G>,
}

fn sin_panico(que: &str, f: impl FnOnce()) {
    if std::panic::catch_unwind(std::panic::AssertUnwindSafe(f)).is_err() {
        eprintln!("[tareas] el {} de una tarea de Rust entro en panico", que);
    }
}

extern "C" fn correr_trabajo<T, F: FnOnce() -> T, G: FnOnce(T)>(d: *mut c_void) {
    let estado = unsafe { &mut *(d as *mut EstadoTarea<T, F, G>) };
    sin_panico("trabajo", || {
        if let Some(t) = estado.trabajo.take() { estado.resultado = Some(t()); }
    });
}

extern "C" fn correr_al_terminar<T, F: FnOnce() -> T, G: FnOnce(T)>(d: *mut c_void) {
    let estado = unsafe { &mut *(d as *mut EstadoTarea<T, F, G>) };
    sin_panico("al_terminar", || {
        if let (Some(r), Some(g)) = (estado.resultado.take(), estado.al_terminar.take()) { g(r); }
    });
}

extern "C" fn liberar_estado<T, F, G>(d: *mut c_void) {
    drop(unsafe { Box::from_raw(d as *mut EstadoTarea<T, F, G>) });
}

extern "C" fn correr_funcion<F: FnOnce()>(d: *mut c_void) {
    let f = unsafe { &mut *(d as *mut Option<F>) };
    sin_panico("codigo", || { if let Some(f) = f.take() { f(); } });
}

extern "C" fn liberar_funcion<F>(d: *mut c_void) {
    drop(unsafe { Box::from_raw(d as *mut Option<F>) });
}

impl Tareas {
    fn disponible(&self) -> bool {
        !self.srv.is_null() && unsafe { (*self.srv).version } >= 20
    }

    /// Corre `trabajo` en otro hilo y despues `al_terminar(resultado)` en el
    /// hilo principal. Devuelve el id de la tarea, o 0 si no se pudo.
    pub fn en_segundo_plano<T, F, G>(&self, trabajo: F, al_terminar: G) -> i32
    where
        T: Send + 'static,
        F: FnOnce() -> T + Send + 'static,
        G: FnOnce(T) + 'static,
    {
        if !self.disponible() { return 0; }
        let estado: Box<EstadoTarea<T, F, G>> =
            Box::new(EstadoTarea { trabajo: Some(trabajo), resultado: None, al_terminar: Some(al_terminar) });
        let d = Box::into_raw(estado) as *mut c_void;
        unsafe {
            ((*self.srv).tarea_en_segundo_plano)(
                Some(correr_trabajo::<T, F, G>),
                Some(correr_al_terminar::<T, F, G>),
                Some(liberar_estado::<T, F, G>),
                d,
            )
        }
    }

    /// Corre `f` en el hilo principal antes del proximo actualizar. Se puede
    /// llamar desde un trabajo en segundo plano.
    pub fn en_hilo_principal<F: FnOnce() + Send + 'static>(&self, f: F) -> i32 {
        if !self.disponible() { return 0; }
        let d = Box::into_raw(Box::new(Some(f))) as *mut c_void;
        unsafe { ((*self.srv).tarea_en_hilo_principal)(Some(correr_funcion::<F>), Some(liberar_funcion::<F>), d) }
    }

    /// Corre `f` pasados esos segundos de juego (la pausa no cuenta).
    pub fn despues<F: FnOnce() + 'static>(&self, segundos: f32, f: F) -> i32 {
        if !self.disponible() { return 0; }
        let d = Box::into_raw(Box::new(Some(f))) as *mut c_void;
        unsafe { ((*self.srv).tarea_despues)(segundos, Some(correr_funcion::<F>), Some(liberar_funcion::<F>), d) }
    }

    pub fn cancelar(&self, id: i32) -> bool {
        self.disponible() && unsafe { ((*self.srv).tarea_cancelar)(id) }
    }

    /// Dentro de un trabajo largo: true si se cancelo, para cortar antes.
    pub fn cancelada(&self) -> bool {
        self.disponible() && unsafe { ((*self.srv).tarea_cancelada)() }
    }

    pub fn es_hilo_principal(&self) -> bool {
        !self.disponible() || unsafe { ((*self.srv).es_hilo_principal)() }
    }
}

// --- Red (v21) ---------------------------------------------------------------

#[repr(C)]
pub struct AvisoRedC {
    pub aviso: c_int,
    pub jugador: c_int,
    pub motivo: c_int,
    pub tipo: *const c_char,
    pub datos: *const c_void,
    pub tam: c_int,
    pub canal: c_int,
    pub texto: *const c_char,
    pub aceptar: bool,
}

pub type OyenteRedC = Option<extern "C" fn(*mut c_void, *mut AvisoRedC)>;

/// Como viaja un mensaje.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Canal {
    /// Puede perderse (posiciones que se mandan seguido). Hasta 1100 bytes.
    NoConfiable = 0,
    /// Llega siempre, en cualquier orden.
    Confiable = 1,
    /// Llega siempre y en el orden en que se mando.
    EnOrden = 2,
}

/// Por que se corto o fallo una conexion.
pub mod motivo {
    pub const NINGUNO: i32 = 0;
    pub const CERRADA_POR_OTRO: i32 = 1;
    pub const SIN_RESPUESTA: i32 = 2;
    pub const SERVIDOR_LLENO: i32 = 3;
    pub const VERSION_DISTINTA: i32 = 4;
    pub const JUEGO_DISTINTO: i32 = 5;
    pub const CLAVE_INCORRECTA: i32 = 6;
    pub const ENVIO_PERDIDO: i32 = 7;
    pub const CERRADA_LOCAL: i32 = 8;
    pub const RECHAZADO_POR_SERVIDOR: i32 = 9;
    pub const EXPULSADO: i32 = 10;
    pub const NOMBRE_NO_RESUELTO: i32 = 11;
    pub const SIN_ENTRADA: i32 = 12;
}

/// Arma un mensaje: numeros en little-endian, textos con su largo delante.
#[derive(Default, Clone)]
pub struct Escritor {
    bytes: Vec<u8>,
}

impl Escritor {
    pub fn new() -> Self { Self::default() }
    pub fn entero(&mut self, v: i32) -> &mut Self { self.bytes.extend_from_slice(&v.to_le_bytes()); self }
    pub fn real(&mut self, v: f32) -> &mut Self { self.bytes.extend_from_slice(&v.to_le_bytes()); self }
    pub fn logico(&mut self, v: bool) -> &mut Self { self.bytes.push(v as u8); self }
    pub fn texto(&mut self, v: &str) -> &mut Self {
        let b = v.as_bytes();
        let n = b.len().min(65535);
        self.bytes.extend_from_slice(&(n as u16).to_le_bytes());
        self.bytes.extend_from_slice(&b[..n]);
        self
    }
    pub fn bytes(&mut self, v: &[u8]) -> &mut Self { self.bytes.extend_from_slice(v); self }
    pub fn datos(&self) -> &[u8] { &self.bytes }
}

/// Lee un mensaje en el mismo orden en que se armo. Si faltan datos
/// devuelve 0, false o "" y `ok()` pasa a false.
pub struct Lector<'a> {
    datos: &'a [u8],
    pos: usize,
    ok: bool,
}

impl<'a> Lector<'a> {
    pub fn new(datos: &'a [u8]) -> Self { Lector { datos, pos: 0, ok: true } }
    fn tomar(&mut self, n: usize) -> Option<&'a [u8]> {
        if self.pos + n > self.datos.len() { self.ok = false; self.pos = self.datos.len(); return None; }
        let s = &self.datos[self.pos..self.pos + n];
        self.pos += n;
        Some(s)
    }
    pub fn entero(&mut self) -> i32 {
        self.tomar(4).map(|b| i32::from_le_bytes([b[0], b[1], b[2], b[3]])).unwrap_or(0)
    }
    pub fn real(&mut self) -> f32 {
        self.tomar(4).map(|b| f32::from_le_bytes([b[0], b[1], b[2], b[3]])).unwrap_or(0.0)
    }
    pub fn logico(&mut self) -> bool { self.tomar(1).map(|b| b[0] != 0).unwrap_or(false) }
    pub fn texto(&mut self) -> String {
        let n = match self.tomar(2) { Some(b) => u16::from_le_bytes([b[0], b[1]]) as usize, None => return String::new() };
        self.tomar(n).map(|b| String::from_utf8_lossy(b).into_owned()).unwrap_or_default()
    }
    pub fn datos(&self) -> &'a [u8] { self.datos }
    pub fn quedan(&self) -> usize { self.datos.len() - self.pos }
    pub fn ok(&self) -> bool { self.ok }
}

type OyenteRed = Box<dyn FnMut(&mut AvisoRedC)>;

extern "C" fn llamar_oyente_red(d: *mut c_void, a: *mut AvisoRedC) {
    if d.is_null() || a.is_null() { return; }
    let f = unsafe { &mut *(d as *mut OyenteRed) };
    let a = unsafe { &mut *a };
    if std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| f(a))).is_err() {
        eprintln!("[red] un oyente de red de Rust entro en panico");
    }
}

extern "C" fn liberar_oyente_red(d: *mut c_void) {
    drop(unsafe { Box::from_raw(d as *mut OyenteRed) });
}

fn texto_c(p: *const c_char) -> String {
    if p.is_null() { String::new() } else { unsafe { CStr::from_ptr(p) }.to_string_lossy().into_owned() }
}

fn cadena(s: &str) -> CString { CString::new(s).unwrap_or_default() }

/// Partidas en red. Los oyentes son de este script: se quitan solos al
/// detenerlo, recargarlo o cambiar de escena. Todo desde el hilo principal.
///
/// ```ignore
/// let red = ctx.red();
/// red.iniciar_servidor(7777, 8, "");
/// red.al_recibir("disparo", |jugador, m| { let x = m.real(); });
/// red.enviar_a_todos("disparo", Escritor::new().real(1.5).datos(), Canal::EnOrden);
/// ```
#[derive(Clone, Copy)]
pub struct Red {
    srv: *const ScriptServices,
}

impl Red {
    /// false si este motor no trae la red nueva.
    pub fn disponible(&self) -> bool {
        !self.srv.is_null() && unsafe { (*self.srv).version } >= 21
    }

    /// Abre la partida. clave vacia: entra cualquiera.
    pub fn iniciar_servidor(&self, puerto: i32, max_jugadores: i32, clave: &str) -> bool {
        self.iniciar_servidor_con(puerto, max_jugadores, clave, 0, false, "")
    }

    /// id_juego != 0 deja afuera a otros juegos; dedicado: el servidor no juega.
    pub fn iniciar_servidor_con(&self, puerto: i32, max_jugadores: i32, clave: &str, id_juego: u32,
                                dedicado: bool, ip_escucha: &str) -> bool {
        if !self.disponible() { return false; }
        let (c, ip) = (cadena(clave), cadena(ip_escucha));
        unsafe { ((*self.srv).red_iniciar_servidor)(puerto, max_jugadores, c.as_ptr(), id_juego, ip.as_ptr(), !dedicado) }
    }

    /// direccion: IP o nombre. datos_entrada llega al servidor (al_pedir_entrada).
    pub fn conectar(&self, direccion: &str, puerto: i32, clave: &str, datos_entrada: &str) -> bool {
        self.conectar_con(direccion, puerto, clave, datos_entrada, 0)
    }

    pub fn conectar_con(&self, direccion: &str, puerto: i32, clave: &str, datos_entrada: &str,
                        id_juego: u32) -> bool {
        if !self.disponible() { return false; }
        let (d, c, e) = (cadena(direccion), cadena(clave), cadena(datos_entrada));
        unsafe { ((*self.srv).red_conectar_a)(d.as_ptr(), puerto, c.as_ptr(), e.as_ptr(), id_juego) }
    }

    pub fn desconectar(&self) { if self.disponible() { unsafe { ((*self.srv).red_cerrar)() } } }
    pub fn expulsar(&self, jugador: i32) -> bool {
        self.disponible() && unsafe { ((*self.srv).red_expulsar)(jugador) }
    }
    fn estado(&self) -> i32 { if self.disponible() { unsafe { ((*self.srv).red_estado)() } } else { 0 } }
    pub fn es_servidor(&self) -> bool { self.estado() == 1 }
    pub fn conectando(&self) -> bool { self.estado() == 2 }
    pub fn esta_conectado(&self) -> bool { self.estado() == 3 }
    pub fn en_partida(&self) -> bool { self.es_servidor() || self.esta_conectado() }
    /// 0 el servidor, 1.. los clientes, -1 sin partida.
    pub fn mi_id(&self) -> i32 { if self.disponible() { unsafe { ((*self.srv).red_mi_peer_id)() } } else { -1 } }
    pub fn jugadores(&self) -> Vec<i32> {
        if !self.disponible() { return Vec::new(); }
        let n = unsafe { ((*self.srv).red_jugadores)(std::ptr::null_mut(), 0) };
        let mut v = vec![0i32; n.max(0) as usize];
        let m = unsafe { ((*self.srv).red_jugadores)(v.as_mut_ptr(), n) };
        v.truncate(m.max(0).min(n.max(0)) as usize);
        v
    }
    /// Ida y vuelta en milisegundos (-1 si no se sabe).
    pub fn ping(&self, jugador: i32) -> f32 {
        if self.disponible() { unsafe { ((*self.srv).red_ping)(jugador) } } else { -1.0 }
    }
    /// Fraccion de paquetes perdidos (0..1).
    pub fn perdida(&self, jugador: i32) -> f32 {
        if self.disponible() { unsafe { ((*self.srv).red_perdida)(jugador) } } else { 0.0 }
    }
    /// Ver el modulo `motivo`.
    pub fn ultimo_motivo(&self) -> i32 {
        if self.disponible() { unsafe { ((*self.srv).red_ultimo_motivo)() } } else { 0 }
    }

    pub fn enviar(&self, jugador: i32, tipo: &str, datos: &[u8], canal: Canal) -> bool {
        if !self.disponible() { return false; }
        let t = cadena(tipo);
        unsafe {
            ((*self.srv).red_enviar_mensaje)(jugador, t.as_ptr(), datos.as_ptr() as *const c_void,
                                             datos.len() as c_int, canal as c_int)
        }
    }
    /// Del servidor a todos; del cliente, al servidor.
    pub fn enviar_a_todos(&self, tipo: &str, datos: &[u8], canal: Canal) -> bool {
        self.enviar(-1, tipo, datos, canal)
    }

    /// Mensajes que no tomo ningun oyente: (jugador, tipo, datos).
    pub fn recibir(&self) -> Option<(i32, String, Vec<u8>)> {
        if !self.disponible() { return None; }
        let (mut jugador, mut canal, mut tam) = (0 as c_int, 0 as c_int, 0 as c_int);
        let mut tipo = [0 as c_char; 40];
        let r = unsafe {
            ((*self.srv).red_recibir_mensaje)(&mut jugador, tipo.as_mut_ptr(), 40, &mut canal,
                                              std::ptr::null_mut(), 0, &mut tam)
        };
        if r == 0 { return None; }
        let mut datos = vec![0u8; tam.max(0) as usize];
        let r = unsafe {
            ((*self.srv).red_recibir_mensaje)(&mut jugador, tipo.as_mut_ptr(), 40, &mut canal,
                                              datos.as_mut_ptr() as *mut c_void, tam, &mut tam)
        };
        if r != 1 { return None; }
        Some((jugador, texto_c(tipo.as_ptr()), datos))
    }

    fn suscribir(&self, aviso: i32, tipo: &str, f: OyenteRed) -> i32 {
        if !self.disponible() { return 0; }
        let t = cadena(tipo);
        let d = Box::into_raw(Box::new(f)) as *mut c_void;
        unsafe {
            ((*self.srv).red_suscribir)(aviso, t.as_ptr(), Some(llamar_oyente_red),
                                        Some(liberar_oyente_red), d)
        }
    }

    /// Llega un mensaje de ese tipo ("" = de cualquiera).
    pub fn al_recibir<F: FnMut(i32, &mut Lector) + 'static>(&self, tipo: &str, mut f: F) -> i32 {
        self.suscribir(7, tipo, Box::new(move |a: &mut AvisoRedC| {
            let datos: &[u8] = if a.datos.is_null() || a.tam <= 0 { &[] } else {
                unsafe { std::slice::from_raw_parts(a.datos as *const u8, a.tam as usize) }
            };
            let mut m = Lector::new(datos);
            f(a.jugador, &mut m);
        }))
    }
    /// Servidor: entro un jugador.
    pub fn al_conectar_jugador<F: FnMut(i32) + 'static>(&self, mut f: F) -> i32 {
        self.suscribir(1, "", Box::new(move |a: &mut AvisoRedC| f(a.jugador)))
    }
    /// Servidor: se fue un jugador (jugador, motivo).
    pub fn al_desconectar_jugador<F: FnMut(i32, i32) + 'static>(&self, mut f: F) -> i32 {
        self.suscribir(2, "", Box::new(move |a: &mut AvisoRedC| f(a.jugador, a.motivo)))
    }
    /// Cliente: entre a la partida.
    pub fn al_conectarse<F: FnMut() + 'static>(&self, mut f: F) -> i32 {
        self.suscribir(3, "", Box::new(move |_a: &mut AvisoRedC| f()))
    }
    /// Cliente: no pude entrar (motivo).
    pub fn al_fallar_conexion<F: FnMut(i32) + 'static>(&self, mut f: F) -> i32 {
        self.suscribir(4, "", Box::new(move |a: &mut AvisoRedC| f(a.motivo)))
    }
    /// Cliente: estaba adentro y se corto (motivo).
    pub fn al_perder_conexion<F: FnMut(i32) + 'static>(&self, mut f: F) -> i32 {
        self.suscribir(5, "", Box::new(move |a: &mut AvisoRedC| f(a.motivo)))
    }
    /// Servidor: alguien quiere entrar con ese texto. false lo deja afuera.
    pub fn al_pedir_entrada<F: FnMut(i32, &str) -> bool + 'static>(&self, mut f: F) -> i32 {
        self.suscribir(6, "", Box::new(move |a: &mut AvisoRedC| {
            let texto = texto_c(a.texto);
            a.aceptar = f(a.jugador, &texto);
        }))
    }
    pub fn quitar_oyente(&self, id: i32) -> bool {
        self.disponible() && unsafe { ((*self.srv).red_desuscribir)(id) }
    }

    fn v22(&self) -> bool {
        !self.srv.is_null() && unsafe { (*self.srv).version } >= 22
    }
    /// Solo el servidor: todos los jugadores pasan a esa escena (nombre o
    /// id). Mientras carga, los mensajes esperan a los scripts de la escena
    /// nueva.
    pub fn cambiar_escena_para_todos(&self, escena: &str) -> bool {
        if !self.v22() { return false; }
        let c = cadena(escena);
        unsafe { ((*self.srv).red_cambiar_escena_para_todos)(c.as_ptr()) }
    }
    /// Servidor: todos los jugadores terminaron de cargar la escena.
    pub fn al_escena_lista_en_todos<F: FnMut(&str) + 'static>(&self, mut f: F) -> i32 {
        if !self.v22() { return 0; }
        self.suscribir(8, "", Box::new(move |a: &mut AvisoRedC| f(&texto_c(a.texto))))
    }
}

pub struct Contexto {
    pub api: *const ApiScriptGameObject,
    pub srv: *const ScriptServices,
    pub owner: *mut c_void,
}

impl Contexto {
    pub fn propio(&self) -> Entidad { Entidad { api: self.api, ptr: self.owner } }
    pub fn input(&self) -> Input { Input { srv: self.srv } }
    pub fn escenas(&self) -> Escenas { Escenas { srv: self.srv } }
    pub fn tareas(&self) -> Tareas { Tareas { srv: self.srv } }
    pub fn red(&self) -> Red { Red { srv: self.srv } }
    pub fn partida(&self) -> Partida { Partida { srv: self.srv } }
    pub fn imprimir(&self, texto: &str) {
        if self.api.is_null() { return; }
        if let Ok(c) = CString::new(texto) {
            unsafe { ((*self.api).imprimir_consola)(c.as_ptr()); }
        }
    }
    pub fn objeto_por_nombre(&self, nombre: &str) -> Entidad {
        if self.srv.is_null() { return Entidad { api: self.api, ptr: std::ptr::null_mut() }; }
        let c = cadena(nombre);
        let ptr = unsafe { ((*self.srv).objeto_por_nombre)(c.as_ptr()) };
        Entidad { api: self.api, ptr }
    }
    pub fn objeto_activo_por_nombre(&self, nombre: &str) -> Entidad {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 26 {
            return Entidad { api: self.api, ptr: std::ptr::null_mut() };
        }
        let c = cadena(nombre);
        let ptr = unsafe { ((*self.srv).objeto_activo_por_nombre)(c.as_ptr()) };
        Entidad { api: self.api, ptr }
    }
    pub fn objetos_por_nombre(&self, nombre: &str) -> Vec<Entidad> {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 15 { return Vec::new(); }
        let c = cadena(nombre);
        let total = unsafe { ((*self.srv).objetos_por_nombre)(c.as_ptr(), std::ptr::null_mut(), 0) };
        if total <= 0 { return Vec::new(); }
        let mut buf: Vec<*mut c_void> = vec![std::ptr::null_mut(); total as usize];
        let escritos = unsafe { ((*self.srv).objetos_por_nombre)(c.as_ptr(), buf.as_mut_ptr(), total) };
        let n = (escritos.max(0) as usize).min(buf.len());
        buf.into_iter().take(n).map(|ptr| Entidad { api: self.api, ptr }).collect()
    }
    pub fn reproducir_musica(&self, ruta: &str, volumen: f32, fundido: f32, bucle: bool) -> bool {
        if self.srv.is_null() { return false; }
        let c = cadena(ruta);
        unsafe {
            if (*self.srv).version >= 26 {
                ((*self.srv).reproducir_musica_bucle)(c.as_ptr(), volumen, fundido, bucle)
            } else {
                ((*self.srv).reproducir_musica)(c.as_ptr(), volumen, fundido)
            }
        }
    }
    pub fn musica_actual(&self) -> String {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 26 { return String::new(); }
        texto_c(unsafe { ((*self.srv).musica_actual)() })
    }
    pub fn musica_sonando(&self) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 26 { return false; }
        unsafe { ((*self.srv).musica_sonando)() }
    }
    /// Prende, funde o apaga un efecto de pantalla (la ruta de un .frag o
    /// .glsl del proyecto). `segundos` = 0 lo cambia de una vez.
    pub fn fijar_efecto_pantalla(&self, nombre: &str, intensidad: f32, segundos: f32) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 28 { return false; }
        let c = cadena(nombre);
        unsafe { ((*self.srv).fijar_efecto_pantalla)(c.as_ptr(), intensidad, segundos) }
    }
    pub fn efecto_pantalla(&self, nombre: &str) -> f32 {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 28 { return 0.0; }
        let c = cadena(nombre);
        unsafe { ((*self.srv).efecto_pantalla)(c.as_ptr()) }
    }
    pub fn fijar_parametro_efecto_pantalla(&self, nombre: &str, indice: i32, valor: f32) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 28 { return false; }
        let c = cadena(nombre);
        unsafe { ((*self.srv).fijar_parametro_efecto_pantalla)(c.as_ptr(), indice, valor) }
    }
    pub fn quitar_efectos_pantalla(&self) {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 28 { return; }
        unsafe { ((*self.srv).quitar_efectos_pantalla)() }
    }
    /// Rayo que solo toca las capas de la mascara (bit 0 = capa 0). Devuelve
    /// la distancia al impacto, o None. La mascara se arma con mascara_de_capa.
    pub fn raycast_capas(&self, origen: (f32, f32, f32), direccion: (f32, f32, f32), alcance: f32, mascara: u32) -> Option<f32> {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 29 { return None; }
        let mut d: f32 = 0.0;
        let nulo = std::ptr::null_mut();
        let toca = unsafe {
            ((*self.srv).raycast_capas)(origen.0, origen.1, origen.2, direccion.0, direccion.1, direccion.2,
                alcance, mascara, &mut d, nulo, nulo, nulo, nulo, nulo, nulo, std::ptr::null_mut())
        };
        if toca { Some(d) } else { None }
    }
    pub fn mascara_de_capa(&self, nombre: &str) -> u32 {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 29 { return 0; }
        let c = cadena(nombre);
        unsafe { ((*self.srv).mascara_de_capa)(c.as_ptr()) }
    }
    pub fn cuerpo_dormido(&self, objeto: &Entidad) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 29 { return false; }
        unsafe { ((*self.srv).cuerpo_dormido)(objeto.ptr) }
    }
    pub fn despertar_cuerpo(&self, objeto: &Entidad) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 29 { return false; }
        unsafe { ((*self.srv).despertar_cuerpo)(objeto.ptr) }
    }
    /// "bajo", "medio", "alto" o "personalizado".
    pub fn calidad_perfil(&self) -> String {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 29 { return "personalizado".to_string(); }
        texto_c(unsafe { ((*self.srv).calidad_perfil)() })
    }
    /// Aplica un perfil de calidad mientras dura la partida (no se guarda).
    pub fn calidad_fijar_perfil(&self, perfil: &str) -> bool {
        if self.srv.is_null() || unsafe { (*self.srv).version } < 29 { return false; }
        let c = cadena(perfil);
        unsafe { ((*self.srv).calidad_fijar_perfil)(c.as_ptr()) }
    }
}

pub trait Comportamiento: Default {
    fn iniciar(&mut self, _ctx: &Contexto) {}
    fn al_activar(&mut self, _ctx: &Contexto) {}
    fn al_desactivar(&mut self, _ctx: &Contexto) {}
    fn actualizar(&mut self, _ctx: &Contexto, _dt: f32) {}
    fn detener(&mut self, _ctx: &Contexto) {}
    fn contacto(&mut self, _ctx: &Contexto, _propio: *mut c_void, _otro: *mut c_void, _tipo: i32) {}
}

pub trait CampoReflejado {
    fn tipo_tag() -> &'static str;
    fn a_json(&self) -> String;
    fn desde_str(&mut self, s: &str);
}

impl CampoReflejado for i32 {
    fn tipo_tag() -> &'static str { "int" }
    fn a_json(&self) -> String { self.to_string() }
    fn desde_str(&mut self, s: &str) { if let Ok(v) = s.trim().parse::<i32>() { *self = v; } }
}
impl CampoReflejado for f32 {
    fn tipo_tag() -> &'static str { "float" }
    fn a_json(&self) -> String { format!("{}", self) }
    fn desde_str(&mut self, s: &str) { if let Ok(v) = s.trim().parse::<f32>() { *self = v; } }
}
impl CampoReflejado for f64 {
    fn tipo_tag() -> &'static str { "double" }
    fn a_json(&self) -> String { format!("{}", self) }
    fn desde_str(&mut self, s: &str) { if let Ok(v) = s.trim().parse::<f64>() { *self = v; } }
}
impl CampoReflejado for bool {
    fn tipo_tag() -> &'static str { "bool" }
    fn a_json(&self) -> String { if *self { "true".into() } else { "false".into() } }
    fn desde_str(&mut self, s: &str) { *self = s.trim() == "true" || s.trim() == "1"; }
}
impl CampoReflejado for String {
    fn tipo_tag() -> &'static str { "string" }
    fn a_json(&self) -> String {
        let esc = self.replace('\\', "\\\\").replace('"', "\\\"");
        format!("\"{}\"", esc)
    }
    fn desde_str(&mut self, s: &str) { *self = s.to_string(); }
}

pub struct ContenedorRust<T: Comportamiento> {
    pub instancia: T,
    pub api: *const ApiScriptGameObject,
    pub srv: *const ScriptServices,
    pub json_cache: CString,
}

#[macro_export]
macro_rules! funshi_script {
    ($tipo:ty $( { $($campo:ident : $ctipo:ty),* $(,)? } )?) => {
        #[no_mangle]
        pub extern "C" fn funshi_rs_version_abi() -> i32 {
            $crate::VERSION_ABI_RUST
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_crear(
            api: *const $crate::ApiScriptGameObject,
            srv: *const $crate::ScriptServices,
        ) -> *mut ::std::os::raw::c_void {
            let caja = Box::new($crate::ContenedorRust::<$tipo> {
                instancia: <$tipo>::default(),
                api,
                srv,
                json_cache: ::std::ffi::CString::new("[]").unwrap(),
            });
            Box::into_raw(caja) as *mut ::std::os::raw::c_void
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_destruir(inst: *mut ::std::os::raw::c_void) {
            if !inst.is_null() {
                unsafe {
                    drop(Box::from_raw(inst as *mut $crate::ContenedorRust<$tipo>));
                }
            }
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_iniciar(
            inst: *mut ::std::os::raw::c_void,
            owner: *mut ::std::os::raw::c_void,
        ) {
            if inst.is_null() { return; }
            unsafe {
                let c = &mut *(inst as *mut $crate::ContenedorRust<$tipo>);
                let ctx = $crate::Contexto { api: c.api, srv: c.srv, owner };
                <$tipo as $crate::Comportamiento>::iniciar(&mut c.instancia, &ctx);
            }
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_activar(
            inst: *mut ::std::os::raw::c_void,
            owner: *mut ::std::os::raw::c_void,
        ) {
            if inst.is_null() { return; }
            unsafe {
                let c = &mut *(inst as *mut $crate::ContenedorRust<$tipo>);
                let ctx = $crate::Contexto { api: c.api, srv: c.srv, owner };
                <$tipo as $crate::Comportamiento>::al_activar(&mut c.instancia, &ctx);
            }
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_desactivar(
            inst: *mut ::std::os::raw::c_void,
            owner: *mut ::std::os::raw::c_void,
        ) {
            if inst.is_null() { return; }
            unsafe {
                let c = &mut *(inst as *mut $crate::ContenedorRust<$tipo>);
                let ctx = $crate::Contexto { api: c.api, srv: c.srv, owner };
                <$tipo as $crate::Comportamiento>::al_desactivar(&mut c.instancia, &ctx);
            }
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_actualizar(
            inst: *mut ::std::os::raw::c_void,
            owner: *mut ::std::os::raw::c_void,
            dt: f32,
        ) {
            if inst.is_null() { return; }
            unsafe {
                let c = &mut *(inst as *mut $crate::ContenedorRust<$tipo>);
                let ctx = $crate::Contexto { api: c.api, srv: c.srv, owner };
                <$tipo as $crate::Comportamiento>::actualizar(&mut c.instancia, &ctx, dt);
            }
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_detener(
            inst: *mut ::std::os::raw::c_void,
            owner: *mut ::std::os::raw::c_void,
        ) {
            if inst.is_null() { return; }
            unsafe {
                let c = &mut *(inst as *mut $crate::ContenedorRust<$tipo>);
                let ctx = $crate::Contexto { api: c.api, srv: c.srv, owner };
                <$tipo as $crate::Comportamiento>::detener(&mut c.instancia, &ctx);
            }
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_contacto(
            inst: *mut ::std::os::raw::c_void,
            owner: *mut ::std::os::raw::c_void,
            propio: *mut ::std::os::raw::c_void,
            otro: *mut ::std::os::raw::c_void,
            tipo: i32,
        ) {
            if inst.is_null() { return; }
            unsafe {
                let c = &mut *(inst as *mut $crate::ContenedorRust<$tipo>);
                let ctx = $crate::Contexto { api: c.api, srv: c.srv, owner };
                <$tipo as $crate::Comportamiento>::contacto(&mut c.instancia, &ctx, propio, otro, tipo);
            }
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_campos_json(
            inst: *mut ::std::os::raw::c_void,
        ) -> *const ::std::os::raw::c_char {
            if inst.is_null() { return ::std::ptr::null(); }
            unsafe {
                let c = &mut *(inst as *mut $crate::ContenedorRust<$tipo>);
                let mut items: Vec<String> = Vec::new();
                $(
                    $(
                        items.push(format!(
                            "{{\"name\":\"{}\",\"type\":\"{}\",\"value\":{}}}",
                            stringify!($campo),
                            <$ctipo as $crate::CampoReflejado>::tipo_tag(),
                            $crate::CampoReflejado::a_json(&c.instancia.$campo),
                        ));
                    )*
                )?
                let json = format!("[{}]", items.join(","));
                c.json_cache = ::std::ffi::CString::new(json).unwrap_or_else(|_| ::std::ffi::CString::new("[]").unwrap());
                c.json_cache.as_ptr()
            }
        }

        #[no_mangle]
        pub extern "C" fn funshi_rs_inyectar_json(
            inst: *mut ::std::os::raw::c_void,
            pares_kv: *const ::std::os::raw::c_char,
        ) {
            if inst.is_null() || pares_kv.is_null() { return; }
            unsafe {
                let c = &mut *(inst as *mut $crate::ContenedorRust<$tipo>);
                let _ = &c.instancia;
                let Ok(texto) = ::std::ffi::CStr::from_ptr(pares_kv).to_str() else { return; };
                for linea in texto.lines() {
                    if let Some((k, v)) = linea.split_once('=') {
                        let _ = (k, v);
                        $(
                            $(
                                if k == stringify!($campo) {
                                    $crate::CampoReflejado::desde_str(&mut c.instancia.$campo, v);
                                }
                            )*
                        )?
                    }
                }
            }
        }
    };
}
)RUST";

}  // namespace SdkRustEmbebido

#endif  // SDK_RUST_EMBEBIDO_H
