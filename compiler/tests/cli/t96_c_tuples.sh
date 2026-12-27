# Tuples passed to C by value (§14): a C library of structs from 2 to 64 bytes, integers and
# floats mixed, nested, with arrays; each made by C (make_X), checked by C (is_X) and sent back
# (echo_X); the registers running out; literals written as arguments, without conversions. Then the declarations of mfox compared with those of
# clang -emit-llvm for the same functions. Generated once by a script: the C and the mfox agree.
# no stress
cd "$WORK"
CC=${MFOX_CLANG:-$(command -v clang || command -v clang-19 || command -v clang-18 || command -v clang-17)}
cat > abi.c <<'C'
#include <stdint.h>
#include <stdbool.h>

typedef struct { uint8_t a; uint8_t b; } B2;
typedef struct { uint8_t a; uint8_t b; uint8_t c; } B3;
typedef struct { uint8_t r; uint8_t g; uint8_t b; uint8_t a; } Color;
typedef struct { int32_t i; uint8_t b; } IB;
typedef struct { float x; float y; } F2;
typedef struct { float f; int32_t i; } FI;
typedef struct { int32_t c; bool ok; } CB;
typedef struct { float x; float y; float z; } Vector3;
typedef struct { int32_t a; uint32_t b; int32_t c; } I3;
typedef struct { double d; int64_t l; } DL;
typedef struct { int64_t l; double d; } LD;
typedef struct { float a; float b; float c; float d; } F4;
typedef struct { double d; float f; } DF;
typedef struct { float f; double d; } FD;
typedef struct { uint8_t b; double d; } BD;
typedef struct { void *p; int32_t i; } PI;
typedef struct { Vector3 pos; uint8_t tag[4]; } V3T;
typedef struct { double a; double b; double c; } D3;
typedef struct { Vector3 position; Vector3 target; Vector3 up; float fovy; int32_t projection; } Camera;
typedef struct { float a[8]; float b[8]; } Matrix;

int32_t size_B2(void) { return (int32_t)sizeof(B2); }
B2 make_B2(int32_t s) {
    B2 v;
    v.a = (uint8_t)(s + 0);
    v.b = (uint8_t)(s + 1);
    return v;
}
int32_t is_B2(B2 v, int32_t s) {
    if (v.a != (uint8_t)(s + 0)) return 0;
    if (v.b != (uint8_t)(s + 1)) return 0;
    return 1;
}
B2 echo_B2(B2 v) { return v; }
int32_t size_B3(void) { return (int32_t)sizeof(B3); }
B3 make_B3(int32_t s) {
    B3 v;
    v.a = (uint8_t)(s + 0);
    v.b = (uint8_t)(s + 1);
    v.c = (uint8_t)(s + 2);
    return v;
}
int32_t is_B3(B3 v, int32_t s) {
    if (v.a != (uint8_t)(s + 0)) return 0;
    if (v.b != (uint8_t)(s + 1)) return 0;
    if (v.c != (uint8_t)(s + 2)) return 0;
    return 1;
}
B3 echo_B3(B3 v) { return v; }
int32_t size_Color(void) { return (int32_t)sizeof(Color); }
Color make_Color(int32_t s) {
    Color v;
    v.r = (uint8_t)(s + 0);
    v.g = (uint8_t)(s + 1);
    v.b = (uint8_t)(s + 2);
    v.a = (uint8_t)(s + 3);
    return v;
}
int32_t is_Color(Color v, int32_t s) {
    if (v.r != (uint8_t)(s + 0)) return 0;
    if (v.g != (uint8_t)(s + 1)) return 0;
    if (v.b != (uint8_t)(s + 2)) return 0;
    if (v.a != (uint8_t)(s + 3)) return 0;
    return 1;
}
Color echo_Color(Color v) { return v; }
int32_t size_IB(void) { return (int32_t)sizeof(IB); }
IB make_IB(int32_t s) {
    IB v;
    v.i = (int32_t)(s + 0);
    v.b = (uint8_t)(s + 1);
    return v;
}
int32_t is_IB(IB v, int32_t s) {
    if (v.i != (int32_t)(s + 0)) return 0;
    if (v.b != (uint8_t)(s + 1)) return 0;
    return 1;
}
IB echo_IB(IB v) { return v; }
int32_t size_F2(void) { return (int32_t)sizeof(F2); }
F2 make_F2(int32_t s) {
    F2 v;
    v.x = (float)(s + 0);
    v.y = (float)(s + 1);
    return v;
}
int32_t is_F2(F2 v, int32_t s) {
    if (v.x != (float)(s + 0)) return 0;
    if (v.y != (float)(s + 1)) return 0;
    return 1;
}
F2 echo_F2(F2 v) { return v; }
int32_t size_FI(void) { return (int32_t)sizeof(FI); }
FI make_FI(int32_t s) {
    FI v;
    v.f = (float)(s + 0);
    v.i = (int32_t)(s + 1);
    return v;
}
int32_t is_FI(FI v, int32_t s) {
    if (v.f != (float)(s + 0)) return 0;
    if (v.i != (int32_t)(s + 1)) return 0;
    return 1;
}
FI echo_FI(FI v) { return v; }
int32_t size_CB(void) { return (int32_t)sizeof(CB); }
CB make_CB(int32_t s) {
    CB v;
    v.c = (int32_t)(s + 0);
    v.ok = ((s + 1) % 2 != 0);
    return v;
}
int32_t is_CB(CB v, int32_t s) {
    if (v.c != (int32_t)(s + 0)) return 0;
    if (v.ok != ((s + 1) % 2 != 0)) return 0;
    return 1;
}
CB echo_CB(CB v) { return v; }
int32_t size_Vector3(void) { return (int32_t)sizeof(Vector3); }
Vector3 make_Vector3(int32_t s) {
    Vector3 v;
    v.x = (float)(s + 0);
    v.y = (float)(s + 1);
    v.z = (float)(s + 2);
    return v;
}
int32_t is_Vector3(Vector3 v, int32_t s) {
    if (v.x != (float)(s + 0)) return 0;
    if (v.y != (float)(s + 1)) return 0;
    if (v.z != (float)(s + 2)) return 0;
    return 1;
}
Vector3 echo_Vector3(Vector3 v) { return v; }
int32_t size_I3(void) { return (int32_t)sizeof(I3); }
I3 make_I3(int32_t s) {
    I3 v;
    v.a = (int32_t)(s + 0);
    v.b = (uint32_t)(s + 1);
    v.c = (int32_t)(s + 2);
    return v;
}
int32_t is_I3(I3 v, int32_t s) {
    if (v.a != (int32_t)(s + 0)) return 0;
    if (v.b != (uint32_t)(s + 1)) return 0;
    if (v.c != (int32_t)(s + 2)) return 0;
    return 1;
}
I3 echo_I3(I3 v) { return v; }
int32_t size_DL(void) { return (int32_t)sizeof(DL); }
DL make_DL(int32_t s) {
    DL v;
    v.d = (double)(s + 0);
    v.l = (int64_t)(s + 1);
    return v;
}
int32_t is_DL(DL v, int32_t s) {
    if (v.d != (double)(s + 0)) return 0;
    if (v.l != (int64_t)(s + 1)) return 0;
    return 1;
}
DL echo_DL(DL v) { return v; }
int32_t size_LD(void) { return (int32_t)sizeof(LD); }
LD make_LD(int32_t s) {
    LD v;
    v.l = (int64_t)(s + 0);
    v.d = (double)(s + 1);
    return v;
}
int32_t is_LD(LD v, int32_t s) {
    if (v.l != (int64_t)(s + 0)) return 0;
    if (v.d != (double)(s + 1)) return 0;
    return 1;
}
LD echo_LD(LD v) { return v; }
int32_t size_F4(void) { return (int32_t)sizeof(F4); }
F4 make_F4(int32_t s) {
    F4 v;
    v.a = (float)(s + 0);
    v.b = (float)(s + 1);
    v.c = (float)(s + 2);
    v.d = (float)(s + 3);
    return v;
}
int32_t is_F4(F4 v, int32_t s) {
    if (v.a != (float)(s + 0)) return 0;
    if (v.b != (float)(s + 1)) return 0;
    if (v.c != (float)(s + 2)) return 0;
    if (v.d != (float)(s + 3)) return 0;
    return 1;
}
F4 echo_F4(F4 v) { return v; }
int32_t size_DF(void) { return (int32_t)sizeof(DF); }
DF make_DF(int32_t s) {
    DF v;
    v.d = (double)(s + 0);
    v.f = (float)(s + 1);
    return v;
}
int32_t is_DF(DF v, int32_t s) {
    if (v.d != (double)(s + 0)) return 0;
    if (v.f != (float)(s + 1)) return 0;
    return 1;
}
DF echo_DF(DF v) { return v; }
int32_t size_FD(void) { return (int32_t)sizeof(FD); }
FD make_FD(int32_t s) {
    FD v;
    v.f = (float)(s + 0);
    v.d = (double)(s + 1);
    return v;
}
int32_t is_FD(FD v, int32_t s) {
    if (v.f != (float)(s + 0)) return 0;
    if (v.d != (double)(s + 1)) return 0;
    return 1;
}
FD echo_FD(FD v) { return v; }
int32_t size_BD(void) { return (int32_t)sizeof(BD); }
BD make_BD(int32_t s) {
    BD v;
    v.b = (uint8_t)(s + 0);
    v.d = (double)(s + 1);
    return v;
}
int32_t is_BD(BD v, int32_t s) {
    if (v.b != (uint8_t)(s + 0)) return 0;
    if (v.d != (double)(s + 1)) return 0;
    return 1;
}
BD echo_BD(BD v) { return v; }
int32_t size_PI(void) { return (int32_t)sizeof(PI); }
PI make_PI(int32_t s) {
    PI v;
    v.p = (void *)(intptr_t)(s + 0);
    v.i = (int32_t)(s + 1);
    return v;
}
int32_t is_PI(PI v, int32_t s) {
    if (v.p != (void *)(intptr_t)(s + 0)) return 0;
    if (v.i != (int32_t)(s + 1)) return 0;
    return 1;
}
PI echo_PI(PI v) { return v; }
int32_t size_V3T(void) { return (int32_t)sizeof(V3T); }
V3T make_V3T(int32_t s) {
    V3T v;
    v.pos.x = (float)(s + 0);
    v.pos.y = (float)(s + 1);
    v.pos.z = (float)(s + 2);
    v.tag[0] = (uint8_t)(s + 3);
    v.tag[1] = (uint8_t)(s + 4);
    v.tag[2] = (uint8_t)(s + 5);
    v.tag[3] = (uint8_t)(s + 6);
    return v;
}
int32_t is_V3T(V3T v, int32_t s) {
    if (v.pos.x != (float)(s + 0)) return 0;
    if (v.pos.y != (float)(s + 1)) return 0;
    if (v.pos.z != (float)(s + 2)) return 0;
    if (v.tag[0] != (uint8_t)(s + 3)) return 0;
    if (v.tag[1] != (uint8_t)(s + 4)) return 0;
    if (v.tag[2] != (uint8_t)(s + 5)) return 0;
    if (v.tag[3] != (uint8_t)(s + 6)) return 0;
    return 1;
}
V3T echo_V3T(V3T v) { return v; }
int32_t size_D3(void) { return (int32_t)sizeof(D3); }
D3 make_D3(int32_t s) {
    D3 v;
    v.a = (double)(s + 0);
    v.b = (double)(s + 1);
    v.c = (double)(s + 2);
    return v;
}
int32_t is_D3(D3 v, int32_t s) {
    if (v.a != (double)(s + 0)) return 0;
    if (v.b != (double)(s + 1)) return 0;
    if (v.c != (double)(s + 2)) return 0;
    return 1;
}
D3 echo_D3(D3 v) { return v; }
int32_t size_Camera(void) { return (int32_t)sizeof(Camera); }
Camera make_Camera(int32_t s) {
    Camera v;
    v.position.x = (float)(s + 0);
    v.position.y = (float)(s + 1);
    v.position.z = (float)(s + 2);
    v.target.x = (float)(s + 3);
    v.target.y = (float)(s + 4);
    v.target.z = (float)(s + 5);
    v.up.x = (float)(s + 6);
    v.up.y = (float)(s + 7);
    v.up.z = (float)(s + 8);
    v.fovy = (float)(s + 9);
    v.projection = (int32_t)(s + 10);
    return v;
}
int32_t is_Camera(Camera v, int32_t s) {
    if (v.position.x != (float)(s + 0)) return 0;
    if (v.position.y != (float)(s + 1)) return 0;
    if (v.position.z != (float)(s + 2)) return 0;
    if (v.target.x != (float)(s + 3)) return 0;
    if (v.target.y != (float)(s + 4)) return 0;
    if (v.target.z != (float)(s + 5)) return 0;
    if (v.up.x != (float)(s + 6)) return 0;
    if (v.up.y != (float)(s + 7)) return 0;
    if (v.up.z != (float)(s + 8)) return 0;
    if (v.fovy != (float)(s + 9)) return 0;
    if (v.projection != (int32_t)(s + 10)) return 0;
    return 1;
}
Camera echo_Camera(Camera v) { return v; }
int32_t size_Matrix(void) { return (int32_t)sizeof(Matrix); }
Matrix make_Matrix(int32_t s) {
    Matrix v;
    v.a[0] = (float)(s + 0);
    v.a[1] = (float)(s + 1);
    v.a[2] = (float)(s + 2);
    v.a[3] = (float)(s + 3);
    v.a[4] = (float)(s + 4);
    v.a[5] = (float)(s + 5);
    v.a[6] = (float)(s + 6);
    v.a[7] = (float)(s + 7);
    v.b[0] = (float)(s + 8);
    v.b[1] = (float)(s + 9);
    v.b[2] = (float)(s + 10);
    v.b[3] = (float)(s + 11);
    v.b[4] = (float)(s + 12);
    v.b[5] = (float)(s + 13);
    v.b[6] = (float)(s + 14);
    v.b[7] = (float)(s + 15);
    return v;
}
int32_t is_Matrix(Matrix v, int32_t s) {
    if (v.a[0] != (float)(s + 0)) return 0;
    if (v.a[1] != (float)(s + 1)) return 0;
    if (v.a[2] != (float)(s + 2)) return 0;
    if (v.a[3] != (float)(s + 3)) return 0;
    if (v.a[4] != (float)(s + 4)) return 0;
    if (v.a[5] != (float)(s + 5)) return 0;
    if (v.a[6] != (float)(s + 6)) return 0;
    if (v.a[7] != (float)(s + 7)) return 0;
    if (v.b[0] != (float)(s + 8)) return 0;
    if (v.b[1] != (float)(s + 9)) return 0;
    if (v.b[2] != (float)(s + 10)) return 0;
    if (v.b[3] != (float)(s + 11)) return 0;
    if (v.b[4] != (float)(s + 12)) return 0;
    if (v.b[5] != (float)(s + 13)) return 0;
    if (v.b[6] != (float)(s + 14)) return 0;
    if (v.b[7] != (float)(s + 15)) return 0;
    return 1;
}
Matrix echo_Matrix(Matrix v) { return v; }
int32_t ints5(int64_t a, int64_t b, int64_t c, int64_t d, int64_t e, I3 v, int64_t tail) {
    return a == 1 && b == 2 && c == 3 && d == 4 && e == 5 && is_I3(v, 20) && tail == 6;
}
int32_t ints6(int64_t a, int64_t b, int64_t c, int64_t d, int64_t e, int64_t f, FI v, double tail) {
    return a + b + c + d + e + f == 21 && is_FI(v, 20) && tail == 7.0;
}
int32_t sses8(double a, double b, double c, double d, double e, double f, double g, double h, F2 v, int64_t tail) {
    return a + b + c + d + e + f + g + h == 36.0 && is_F2(v, 20) && tail == 9;
}
int32_t mixed4(int64_t a, int64_t b, int64_t c, int64_t d, DL v, LD w, double tail) {
    return a + b + c + d == 10 && is_DL(v, 20) && is_LD(w, 30) && tail == 0.5;
}
D3 sret5(int64_t a, int64_t b, int64_t c, int64_t d, int64_t e, IB v) {
    D3 r = {(double)(a + b + c + d + e), (double)is_IB(v, 20), 0.0};
    return r;
}
F4 both(Vector3 p, Color c, Camera cam, Matrix m) {
    F4 r = {(float)is_Vector3(p, 20), (float)is_Color(c, 30), (float)is_Camera(cam, 40), (float)is_Matrix(m, 50)};
    return r;
}
C
cat > abi.mfox <<'MFOX'
import io;

type B2 = (a: byte, b: byte);
type B3 = (a: byte, b: byte, c: byte);
type Color = (r: byte, g: byte, b: byte, a: byte);
type IB = (i: i32, b: byte);
type F2 = (x: f32, y: f32);
type FI = (f: f32, i: i32);
type CB = (c: char, ok: bool);
type Vector3 = (x: f32, y: f32, z: f32);
type I3 = (a: i32, b: u32, c: i32);
type DL = (d: float, l: int);
type LD = (l: int, d: float);
type F4 = (a: f32, b: f32, c: f32, d: f32);
type DF = (d: float, f: f32);
type FD = (f: f32, d: float);
type BD = (b: byte, d: float);
type PI = (p: ptr, i: i32);
type V3T = (pos: Vector3, tag: byte[4]);
type D3 = (a: float, b: float, c: float);
type Camera = (position: Vector3, target: Vector3, up: Vector3, fovy: f32, projection: i32);
type Matrix = (a: f32[8], b: f32[8]);

extern def size_B2() -> i32;
extern def make_B2(s: i32) -> B2;
extern def is_B2(v: B2, s: i32) -> i32;
extern def echo_B2(v: B2) -> B2;
extern def size_B3() -> i32;
extern def make_B3(s: i32) -> B3;
extern def is_B3(v: B3, s: i32) -> i32;
extern def echo_B3(v: B3) -> B3;
extern def size_Color() -> i32;
extern def make_Color(s: i32) -> Color;
extern def is_Color(v: Color, s: i32) -> i32;
extern def echo_Color(v: Color) -> Color;
extern def size_IB() -> i32;
extern def make_IB(s: i32) -> IB;
extern def is_IB(v: IB, s: i32) -> i32;
extern def echo_IB(v: IB) -> IB;
extern def size_F2() -> i32;
extern def make_F2(s: i32) -> F2;
extern def is_F2(v: F2, s: i32) -> i32;
extern def echo_F2(v: F2) -> F2;
extern def size_FI() -> i32;
extern def make_FI(s: i32) -> FI;
extern def is_FI(v: FI, s: i32) -> i32;
extern def echo_FI(v: FI) -> FI;
extern def size_CB() -> i32;
extern def make_CB(s: i32) -> CB;
extern def is_CB(v: CB, s: i32) -> i32;
extern def echo_CB(v: CB) -> CB;
extern def size_Vector3() -> i32;
extern def make_Vector3(s: i32) -> Vector3;
extern def is_Vector3(v: Vector3, s: i32) -> i32;
extern def echo_Vector3(v: Vector3) -> Vector3;
extern def size_I3() -> i32;
extern def make_I3(s: i32) -> I3;
extern def is_I3(v: I3, s: i32) -> i32;
extern def echo_I3(v: I3) -> I3;
extern def size_DL() -> i32;
extern def make_DL(s: i32) -> DL;
extern def is_DL(v: DL, s: i32) -> i32;
extern def echo_DL(v: DL) -> DL;
extern def size_LD() -> i32;
extern def make_LD(s: i32) -> LD;
extern def is_LD(v: LD, s: i32) -> i32;
extern def echo_LD(v: LD) -> LD;
extern def size_F4() -> i32;
extern def make_F4(s: i32) -> F4;
extern def is_F4(v: F4, s: i32) -> i32;
extern def echo_F4(v: F4) -> F4;
extern def size_DF() -> i32;
extern def make_DF(s: i32) -> DF;
extern def is_DF(v: DF, s: i32) -> i32;
extern def echo_DF(v: DF) -> DF;
extern def size_FD() -> i32;
extern def make_FD(s: i32) -> FD;
extern def is_FD(v: FD, s: i32) -> i32;
extern def echo_FD(v: FD) -> FD;
extern def size_BD() -> i32;
extern def make_BD(s: i32) -> BD;
extern def is_BD(v: BD, s: i32) -> i32;
extern def echo_BD(v: BD) -> BD;
extern def size_PI() -> i32;
extern def make_PI(s: i32) -> PI;
extern def is_PI(v: PI, s: i32) -> i32;
extern def echo_PI(v: PI) -> PI;
extern def size_V3T() -> i32;
extern def make_V3T(s: i32) -> V3T;
extern def is_V3T(v: V3T, s: i32) -> i32;
extern def echo_V3T(v: V3T) -> V3T;
extern def size_D3() -> i32;
extern def make_D3(s: i32) -> D3;
extern def is_D3(v: D3, s: i32) -> i32;
extern def echo_D3(v: D3) -> D3;
extern def size_Camera() -> i32;
extern def make_Camera(s: i32) -> Camera;
extern def is_Camera(v: Camera, s: i32) -> i32;
extern def echo_Camera(v: Camera) -> Camera;
extern def size_Matrix() -> i32;
extern def make_Matrix(s: i32) -> Matrix;
extern def is_Matrix(v: Matrix, s: i32) -> i32;
extern def echo_Matrix(v: Matrix) -> Matrix;
extern def ints5(a: int, b: int, c: int, d: int, e: int, v: I3, tail: int) -> i32;
extern def ints6(a: int, b: int, c: int, d: int, e: int, f: int, v: FI, tail: float) -> i32;
extern def sses8(a: float, b: float, c: float, d: float, e: float, f: float, g: float, h: float, v: F2, tail: int) -> i32;
extern def mixed4(a: int, b: int, c: int, d: int, v: DL, w: LD, tail: float) -> i32;
extern def sret5(a: int, b: int, c: int, d: int, e: int, v: IB) -> D3;
extern def both(p: Vector3, c: Color, cam: Camera, m: Matrix) -> F4;

def main() {
    b2: B2 = (a: byte(20), b: byte(21));
    io.print(f"B2       {size_B2():2} bytes  C to mfox: {make_B2(10)}");
    io.print(f"                   mfox to C: {is_B2(b2, 20)}, and back: {echo_B2(b2) == b2}");
    b3: B3 = (a: byte(20), b: byte(21), c: byte(22));
    io.print(f"B3       {size_B3():2} bytes  C to mfox: {make_B3(10)}");
    io.print(f"                   mfox to C: {is_B3(b3, 20)}, and back: {echo_B3(b3) == b3}");
    color: Color = (r: byte(20), g: byte(21), b: byte(22), a: byte(23));
    io.print(f"Color    {size_Color():2} bytes  C to mfox: {make_Color(10)}");
    io.print(f"                   mfox to C: {is_Color(color, 20)}, and back: {echo_Color(color) == color}");
    ib: IB = (i: i32(20), b: byte(21));
    io.print(f"IB       {size_IB():2} bytes  C to mfox: {make_IB(10)}");
    io.print(f"                   mfox to C: {is_IB(ib, 20)}, and back: {echo_IB(ib) == ib}");
    f2: F2 = (x: f32(20), y: f32(21));
    io.print(f"F2       {size_F2():2} bytes  C to mfox: {make_F2(10)}");
    io.print(f"                   mfox to C: {is_F2(f2, 20)}, and back: {echo_F2(f2) == f2}");
    fi: FI = (f: f32(20), i: i32(21));
    io.print(f"FI       {size_FI():2} bytes  C to mfox: {make_FI(10)}");
    io.print(f"                   mfox to C: {is_FI(fi, 20)}, and back: {echo_FI(fi) == fi}");
    cb: CB = (c: char(20), ok: true);
    io.print(f"CB       {size_CB():2} bytes  C to mfox: {make_CB(10)}");
    io.print(f"                   mfox to C: {is_CB(cb, 20)}, and back: {echo_CB(cb) == cb}");
    vector3: Vector3 = (x: f32(20), y: f32(21), z: f32(22));
    io.print(f"Vector3  {size_Vector3():2} bytes  C to mfox: {make_Vector3(10)}");
    io.print(f"                   mfox to C: {is_Vector3(vector3, 20)}, and back: {echo_Vector3(vector3) == vector3}");
    i3: I3 = (a: i32(20), b: u32(21), c: i32(22));
    io.print(f"I3       {size_I3():2} bytes  C to mfox: {make_I3(10)}");
    io.print(f"                   mfox to C: {is_I3(i3, 20)}, and back: {echo_I3(i3) == i3}");
    dl: DL = (d: 20.0, l: 21);
    io.print(f"DL       {size_DL():2} bytes  C to mfox: {make_DL(10)}");
    io.print(f"                   mfox to C: {is_DL(dl, 20)}, and back: {echo_DL(dl) == dl}");
    ld: LD = (l: 20, d: 21.0);
    io.print(f"LD       {size_LD():2} bytes  C to mfox: {make_LD(10)}");
    io.print(f"                   mfox to C: {is_LD(ld, 20)}, and back: {echo_LD(ld) == ld}");
    f4: F4 = (a: f32(20), b: f32(21), c: f32(22), d: f32(23));
    io.print(f"F4       {size_F4():2} bytes  C to mfox: {make_F4(10)}");
    io.print(f"                   mfox to C: {is_F4(f4, 20)}, and back: {echo_F4(f4) == f4}");
    df: DF = (d: 20.0, f: f32(21));
    io.print(f"DF       {size_DF():2} bytes  C to mfox: {make_DF(10)}");
    io.print(f"                   mfox to C: {is_DF(df, 20)}, and back: {echo_DF(df) == df}");
    fd: FD = (f: f32(20), d: 21.0);
    io.print(f"FD       {size_FD():2} bytes  C to mfox: {make_FD(10)}");
    io.print(f"                   mfox to C: {is_FD(fd, 20)}, and back: {echo_FD(fd) == fd}");
    bd: BD = (b: byte(20), d: 21.0);
    io.print(f"BD       {size_BD():2} bytes  C to mfox: {make_BD(10)}");
    io.print(f"                   mfox to C: {is_BD(bd, 20)}, and back: {echo_BD(bd) == bd}");
    made_pi := make_PI(10);
    io.print(f"PI       {size_PI():2} bytes  C to mfox: i = {made_pi.i} {is_PI(made_pi, 10)}  mfox to C: {is_PI(echo_PI(made_pi), 10)}");
    v3t: V3T = (pos: (x: f32(20), y: f32(21), z: f32(22)), tag: [byte(23), byte(24), byte(25), byte(26)]);
    io.print(f"V3T      {size_V3T():2} bytes  C to mfox: {make_V3T(10)}");
    io.print(f"                   mfox to C: {is_V3T(v3t, 20)}, and back: {echo_V3T(v3t) == v3t}");
    d3: D3 = (a: 20.0, b: 21.0, c: 22.0);
    io.print(f"D3       {size_D3():2} bytes  C to mfox: {make_D3(10)}");
    io.print(f"                   mfox to C: {is_D3(d3, 20)}, and back: {echo_D3(d3) == d3}");
    camera: Camera = (position: (x: f32(20), y: f32(21), z: f32(22)), target: (x: f32(23), y: f32(24), z: f32(25)), up: (x: f32(26), y: f32(27), z: f32(28)), fovy: f32(29), projection: i32(30));
    io.print(f"Camera   {size_Camera():2} bytes  C to mfox: {make_Camera(10)}");
    io.print(f"                   mfox to C: {is_Camera(camera, 20)}, and back: {echo_Camera(camera) == camera}");
    matrix: Matrix = (a: [f32(20), f32(21), f32(22), f32(23), f32(24), f32(25), f32(26), f32(27)], b: [f32(28), f32(29), f32(30), f32(31), f32(32), f32(33), f32(34), f32(35)]);
    io.print(f"Matrix   {size_Matrix():2} bytes  C to mfox: {make_Matrix(10)}");
    io.print(f"                   mfox to C: {is_Matrix(matrix, 20)}, and back: {echo_Matrix(matrix) == matrix}");
    io.print("-- the registers run out");
    io.print(ints5(1, 2, 3, 4, 5, i3, 6));
    io.print(ints6(1, 2, 3, 4, 5, 6, fi, 7.0));
    io.print(sses8(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, f2, 9));
    lw: LD = (l: 30, d: 31.0);
    io.print(mixed4(1, 2, 3, 4, dl, lw, 0.5));
    io.print(sret5(1, 2, 3, 4, 5, ib));
    io.print(both((x: 20.0, y: 21.0, z: 22.0), (r: 30, g: 31, b: 32, a: 33), make_Camera(40), make_Matrix(50)));
    io.print("-- a literal argument takes the types of the parameter");
    io.print(f"B2       {is_B2((a: 20, b: 21), 20)}");
    io.print(f"B3       {is_B3((a: 20, b: 21, c: 22), 20)}");
    io.print(f"Color    {is_Color((r: 20, g: 21, b: 22, a: 23), 20)}");
    io.print(f"IB       {is_IB((i: 20, b: 21), 20)}");
    io.print(f"F2       {is_F2((x: 20.0, y: 21.0), 20)}");
    io.print(f"FI       {is_FI((f: 20.0, i: 21), 20)}");
    io.print(f"Vector3  {is_Vector3((x: 20.0, y: 21.0, z: 22.0), 20)}");
    io.print(f"I3       {is_I3((a: 20, b: 21, c: 22), 20)}");
    io.print(f"DL       {is_DL((d: 20.0, l: 21), 20)}");
    io.print(f"LD       {is_LD((l: 20, d: 21.0), 20)}");
    io.print(f"F4       {is_F4((a: 20.0, b: 21.0, c: 22.0, d: 23.0), 20)}");
    io.print(f"DF       {is_DF((d: 20.0, f: 21.0), 20)}");
    io.print(f"FD       {is_FD((f: 20.0, d: 21.0), 20)}");
    io.print(f"BD       {is_BD((b: 20, d: 21.0), 20)}");
    io.print(f"V3T      {is_V3T((pos: (x: 20.0, y: 21.0, z: 22.0), tag: [23, 24, 25, 26]), 20)}");
    io.print(f"D3       {is_D3((a: 20.0, b: 21.0, c: 22.0), 20)}");
    io.print(f"Camera   {is_Camera((position: (x: 20.0, y: 21.0, z: 22.0), target: (x: 23.0, y: 24.0, z: 25.0), up: (x: 26.0, y: 27.0, z: 28.0), fovy: 29.0, projection: 30), 20)}");
    io.print(f"Matrix   {is_Matrix((a: [20.0, 21.0, 22.0, 23.0, 24.0, 25.0, 26.0, 27.0], b: [28.0, 29.0, 30.0, 31.0, 32.0, 33.0, 34.0, 35.0]), 20)}");
}
MFOX
"$CC" -c abi.c -o abi.o || exit 1
"$MFOX" run abi.mfox abi.o
echo "[exit $?]"
# The declarations: those of clang for the definitions of abi.c, those of mfox for its externs,
# the names of the struct types replaced by their contents, the attributes that do not change the
# convention (noundef, the names of the parameters) left out.
"$CC" -S -emit-llvm -O0 abi.c -o abi.ll || exit 1
"$MFOX" build abi.mfox abi.o --emit-ll -o abi_mfox || exit 1
command -v python3 >/dev/null || { echo "skipped: no python3 to compare"; exit 0; }
python3 - abi.ll abi_mfox.ll <<'PY'
import re, sys
def norm(text, kind):
    types = dict(re.findall(r'^(%struct\.\w+) = type (.*)$', text, re.M))
    def expand(s):
        while '%struct.' in s:
            s = re.sub(r'%struct\.\w+', lambda m: types[m.group(0)], s)
        return s
    out = {}
    for line in text.splitlines():
        m = re.match(r'^' + kind + r' (.*?)@"?(\w+)"?\((.*)\)', line)
        if not m: continue
        ret, name, params = m.groups()
        ret = ' '.join(re.sub(r'\b(dso_local|noundef|local_unnamed_addr)\b', '', ret).split())
        params = re.sub(r'\b(noundef|dead_on_unwind|noalias|nocapture|writable|readonly|readnone|nonnull)\b', '', params)
        params = re.sub(r'%(?!struct\.)[\w.]+', '', expand(params))
        params = ', '.join(' '.join(p.split()) for p in params.split(', ') if p.strip())
        out[name] = ret + ' (' + params + ')'
    return out
clang = norm(open(sys.argv[1]).read(), 'define')
mfox = norm(open(sys.argv[2]).read(), 'declare')
same = 0
for name in sorted(clang):
    if name not in mfox:
        continue
    if clang[name] == mfox[name]:
        same += 1
    else:
        print('differ: ' + name + '\n  clang: ' + clang[name] + '\n  mfox:  ' + mfox[name])
print(f"{same} of {len(clang)} declarations as clang")
PY
