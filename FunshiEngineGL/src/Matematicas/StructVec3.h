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
#ifndef STRUCTVEC3_H
#define STRUCTVEC3_H


#include<cmath>
#include<iostream>

// vec3 es header-only a proposito: los scripts C++ incluyen este header (via
// BehaviourReflection.h) y se compilan a una biblioteca aparte que el motor
// abre con dlopen/LoadLibrary. Si algun metodo se definiera en un .cpp del
// motor, el script quedaria con un simbolo sin resolver (el motor no exporta
// los suyos) y no cargaria. Todo metodo nuevo tiene que quedar definido aca.
struct vec3 {
    float x, y, z;
    vec3() :x(0.0), y(0.0), z(0.0) {}
    vec3(float x_, float y_, float z_) :x(x_), y(y_), z(z_) {}
    vec3 operator+(const vec3& v)const {
        return vec3(x + v.x, y + v.y, z + v.z);
    }
    vec3 operator-(const vec3& v)const {
        return vec3(x - v.x, y - v.y, z - v.z);
    }
    vec3 operator*(float k)const {
        return vec3(x * k, y * k, z * k);
    }
    float mag() {
        return sqrt(x * x + y * y + z * z);
    }
    void normaliza() {
        float m = mag();
        x = x / m;
        y = y / m;
        z = z / m;
    }
    float magnitude() const {
        return sqrt(x * x + y * y + z * z);
    }
    float distance(const vec3& v) const {
        return (*this - v).magnitude();
    }
    vec3 prodVetorial(vec3 v) {
        return vec3(
            y * v.z - z * v.y,
            z * v.x - x * v.z,
            x * v.y - y * v.x);
    }
    float dot(const vec3& v) const {
        return x * v.x + y * v.y + z * v.z;
    }
    void print() {
        std::cout << "(" << x << "," << y << "," << z << ")";
    }
};


struct vec2 {
    float x, y;
    vec2() :x(0.0), y(0.0) {}
    vec2(float x_, float y_) :x(x_), y(y_) {}
};


#endif