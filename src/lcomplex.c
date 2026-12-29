/*
  --------------------------------------------------------------------------------
  MIT License

  lcomplex - Copyright (c) 2018 Luiz Henrique de Figueiredo.
                       (c) 2025-2026 Kritzel Kratzel for OneLuaPro.

  Permission is hereby granted, free of charge, to any person obtaining a copy of
  this software and associated documentation files (the "Software"), to deal in 
  the Software without restriction, including without limitation the rights to 
  use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
  the Software, and to permit persons to whom the Software is furnished to do so,
  subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all 
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.
  --------------------------------------------------------------------------------

  Original Copyright Notice
  -------------------------
  lcomplex.c
  C99 complex numbers for Lua 5.3
  Luiz Henrique de Figueiredo <lhf@tecgraf.puc-rio.br>
  26 Jul 2018 17:57:06
  This code is hereby placed in the public domain and also under the MIT license

  --------------------------------------------------------------------------------
  https://github.com/microsoft/STL/issues/3280
  https://github.com/OpenMathLib/OpenBLAS/issues/4073
  https://learn.microsoft.com/en-us/cpp/c-runtime-library/complex-math-support
*/

#include <complex.h>
#include <math.h>
#include <string.h>
#include "lua.h"
#include "lauxlib.h"

/*
  Floating-point safeguards: '*' and '/' must give the same bits as numlu's
  own kernels, so no contraction of a*b+c into an FMA and no fast-math.
  The CMake code sets the floating-point model itself; this is the second
  line of defense. clang and icx (which also defines _MSC_VER on Windows)
  first, then MSVC; gcc knows neither pragma and does not contract under
  -std=c11.
*/
#if defined(__clang__)
  #pragma STDC FP_CONTRACT OFF
#elif defined(_MSC_VER)
  #pragma fp_contract(off)
#endif
#if defined(__FAST_MATH__) || \
    (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
  #error "lcomplex must not be compiled with fast-math or finite-math-only"
#endif

#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
  /* MSVC with limited complex support */
  #if LUA_FLOAT_TYPE == LUA_FLOAT_FLOAT
    #define Complex       _Fcomplex
    #undef  l_mathop
    #define l_mathop(op)  op##f
    #define ZERO          0.0f
    #define ONE           1.0f
  #elif LUA_FLOAT_TYPE == LUA_FLOAT_LONGDOUBLE
    #define Complex       _Lcomplex
    #undef  l_mathop
    #define l_mathop(op)  op##l
    #define ZERO          0.0l
    #define ONE           1.0l
  #else /* double */
    #define Complex       _Dcomplex
    #undef  l_mathop
    #define l_mathop(op)  op
    #define ZERO          0.0
    #define ONE           1.0
  #endif
#else
  /* Standard C99 / IntelLLVM */
  #if !defined(CMPLX) && defined(__clang__)
    /* glibc defines CMPLX only for gcc >= 4.7, not for clang on Linux */
    #define CMPLX(x,y)    __builtin_complex((double)(x),(double)(y))
  #endif
  #define Complex         LUA_NUMBER complex
  #if LUA_FLOAT_TYPE == LUA_FLOAT_FLOAT
    #undef  l_mathop
    #define l_mathop(op)  op##f
    #define ZERO          0.0f
    #define ONE           1.0f
  #elif LUA_FLOAT_TYPE == LUA_FLOAT_LONGDOUBLE
    #undef  l_mathop
    #define l_mathop(op)  op##l
    #define ZERO          0.0l
    #define ONE           1.0l
  #else /* double */
    #undef  l_mathop
    #define l_mathop(op)  op
    #define ZERO          0.0
    #define ONE           1.0
  #endif
#endif
#define Double            LUA_NUMBER

#define MYNAME		"complex"
#define MYTYPE		MYNAME " number"
/* LCOMPLEX_VERSION is a number without quotes, for example 1.2.1 */
#ifndef LCOMPLEX_VERSION
  #error "LCOMPLEX_VERSION is set by CMakeLists.txt"
#endif
#define STRING_(x)	#x
#define STRING(x)	STRING_(x)
#define MYVERSION	"l" MYNAME " " STRING(LCOMPLEX_VERSION)

#define Z(i)		Pget(L,i)
#define O(i)		luaL_optnumber(L,i,0)

#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
#define radd(z,w)	(l_mathop(creal)(z)+l_mathop(creal)(w))
#define iadd(z,w)	(l_mathop(cimag)(z)+l_mathop(cimag)(w))
#define rsub(z,w)	(l_mathop(creal)(z)-l_mathop(creal)(w))
#define isub(z,w)	(l_mathop(cimag)(z)-l_mathop(cimag)(w))
#define rneg(z)		(-(l_mathop(creal)(z)))
#define ineg(z)		(-(l_mathop(cimag)(z)))
#else
#define cadd(z,w)	((z)+(w))
#define csub(z,w)	((z)-(w))
#define cneg(z)		(-(z))
#endif
#define cconj		l_mathop(conj)

static Complex Pget(lua_State *L, int i){
  switch (lua_type(L,i)){
  case LUA_TNUMBER:
#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
    Complex cnum;
    cnum._Val[0] = luaL_checknumber(L,i);
    cnum._Val[1] = ZERO;
    return cnum;
#else
    return luaL_checknumber(L,i);
#endif
  case LUA_TSTRING:
    luaL_error(L,"Argument cannot be a string.");
    /* FALLTHROUGH - luaL_error does not return */
  default:
    return *((Complex*)luaL_checkudata(L,i,MYTYPE));
  }
}

#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
static int Pnew(lua_State *L, Double re, Double im){
  Complex *p = lua_newuserdata(L,sizeof(Complex));
  luaL_setmetatable(L,MYTYPE);
  p->_Val[0] = re;
  p->_Val[1] = im;
  return 1;
}
#else
static int Pnew(lua_State *L, Complex z){
  Complex *p=lua_newuserdata(L,sizeof(Complex));
  luaL_setmetatable(L,MYTYPE);
  *p=z;
  return 1;
}
#endif

/* new value from real and imaginary part, the same in all branches
   (C11 6.2.5: a complex type is laid out like an array of two reals) */
static int Pset(lua_State *L, Double re, Double im){
  Double *p = lua_newuserdata(L,sizeof(Complex));
  luaL_setmetatable(L,MYTYPE);
  p[0] = re;
  p[1] = im;
  return 1;
}

/*
  Delegation: if an operand of a binary metamethod is neither a number, a
  string nor a complex number (e.g. a numlu array in 'z * A'), call that
  operand's own metamethod with both operands in their original order.
  Returns 1 with the result on the stack, or 0 if nothing was delegated.
*/
static int Pdelegate(lua_State *L, const char *event){
  int i;
  for (i = 1; i <= 2; i++){
    int t = lua_type(L,i);
    if ((t == LUA_TTABLE || t == LUA_TUSERDATA) &&
        luaL_testudata(L,i,MYTYPE) == NULL &&
        luaL_getmetafield(L,i,event) != LUA_TNIL){
      lua_pushvalue(L,1);
      lua_pushvalue(L,2);
      lua_call(L,2,1);
      return 1;
    }
  }
  return 0;
}

/*
  '*' and '/' with the same written-out formulas as numlu, every operation
  rounded on its own (no C99 operators on complex types, whose routine
  depends on the compiler and its switches):
  (a+bi)(c+di) = (ac-bd) + (ad+bc)i; division by Smith's method.
  Inf and NaN are not post-processed after C99 annex G.
*/
static int Lmul(lua_State *L){			/** __mul(z,w) */
  Complex z, w;
  Double a, b, c, d;
  if (Pdelegate(L,"__mul")) return 1;
  z = Z(1); w = Z(2);
  a = l_mathop(creal)(z); b = l_mathop(cimag)(z);
  c = l_mathop(creal)(w); d = l_mathop(cimag)(w);
  return Pset(L, a*c - b*d, a*d + b*c);
}

static int Ldiv(lua_State *L){			/** __div(z,w) */
  Complex z, w;
  Double a, b, c, d, r, n;
  if (Pdelegate(L,"__div")) return 1;
  z = Z(1); w = Z(2);
  a = l_mathop(creal)(z); b = l_mathop(cimag)(z);
  c = l_mathop(creal)(w); d = l_mathop(cimag)(w);
  if (l_mathop(fabs)(c) >= l_mathop(fabs)(d)){
    r = d / c;
    n = c + d*r;
    return Pset(L, (a + b*r) / n, (b - a*r) / n);
  }
  else{
    r = c / d;
    n = c*r + d;
    return Pset(L, (a*r + b) / n, (b*r - a) / n);
  }
}

static int Labs(lua_State *L){			/** abs(z) */
  Complex z = Z(1);
  lua_pushnumber(L,l_mathop(hypot)(l_mathop(creal)(z),l_mathop(cimag)(z)));
  return 1;
}

/* lanes: copy a value into another Lua state (clonable full userdata) */
static int Llanesclone(lua_State *L){		/** __lanesclone(dest,src,size) */
  void *dst = lua_touserdata(L,1);
  const void *src = lua_touserdata(L,2);
  luaL_argcheck(L, dst != NULL && src != NULL, 1, "userdata expected");
  luaL_argcheck(L, luaL_checkinteger(L,3) == (lua_Integer)sizeof(Complex), 3,
                "wrong size");
  memcpy(dst,src,sizeof(Complex));
  return 0;
}

static int Lcmplx(lua_State *L){
  // Extension to original lcomplex.c
  // Mimics Fortran cmplx() function
  Double re, im;
  // Check and act according to number of arguments
  if (lua_gettop(L) == 0) {
    // signature 1 - init to (0.0,0.0)
    re = ZERO;
    im = ZERO;
  }
  else if (lua_gettop(L) == 1) {
    // signature 2 - init to (arg,0.0)
    re = luaL_checknumber(L,1);
    im = ZERO;
  }
  else if (lua_gettop(L) == 2) {
    // signature 3 - init to (arg1,arg2)
    re = luaL_checknumber(L,1);
    im = luaL_checknumber(L,2);
  }
  else {
    // bailing out
    return luaL_error(L,"Wrong number of arguments.");
  }
#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
  return Pnew(L, re, im);
#else
  return Pnew(L, CMPLX(re, im));
#endif
}

static int Leq(lua_State *L){			/** __eq(z,w) */
  /* Lua calls __eq only for two userdata (or two tables): delegate to the
     other operand, else a complex number never equals a foreign value */
  if (Pdelegate(L,"__eq")){
    lua_pushboolean(L,lua_toboolean(L,-1));
    return 1;
  }
  if (luaL_testudata(L,1,MYTYPE) == NULL || luaL_testudata(L,2,MYTYPE) == NULL){
    lua_pushboolean(L,0);
    return 1;
  }
#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
  lua_pushboolean(L,l_mathop(creal)(Z(1))==l_mathop(creal)(Z(2)) &&
		  l_mathop(cimag)(Z(1))==l_mathop(cimag)(Z(2)));
#else
  lua_pushboolean(L,Z(1)==Z(2));
#endif
  return 1;
}

static int Ltostring(lua_State *L){		/** tostring(z) */
  Complex z=Z(1);
  LUA_NUMBER x = l_mathop(creal)(z);
  LUA_NUMBER y = l_mathop(cimag)(z);
  lua_settop(L,0);
  if (x!=0 || y==0) lua_pushnumber(L,x);
  if (y!=0){
    if (y==1){
      if (x!=0) lua_pushliteral(L,"+");
    }
    else if (y==-1)
      lua_pushliteral(L,"-");
    else{
      if (y>0 && x!=0) lua_pushliteral(L,"+");
      lua_pushnumber(L,y);
    }
    lua_pushliteral(L,"i");
  }
  lua_concat(L,lua_gettop(L));
  return 1;
}

#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
#define A(f,re,im)	static int L##f(lua_State *L) { return Pnew(L,re,im); }
#define B(f)	static int L##f(lua_State *L) { \
  if (Pdelegate(L,"__" #f)) return 1; \
  return Pnew(L,l_mathop(r##f)(Z(1),Z(2)),l_mathop(i##f)(Z(1),Z(2))); }
#define F(f)	A(f,l_mathop(creal)(l_mathop(c##f)(Z(1))),l_mathop(cimag)(l_mathop(c##f)(Z(1))))
#define H(f)	A(f,l_mathop(r##f)(Z(1)),l_mathop(i##f)(Z(1)))
#define J(f)	static int L##f(lua_State *L) { \
  if (Pdelegate(L,"__" #f)) return 1; \
  return Pnew(L,l_mathop(creal)(l_mathop(c##f)(Z(1),Z(2))), \
              l_mathop(cimag)(l_mathop(c##f)(Z(1),Z(2)))); }
#else
#define A(f,e)	static int L##f(lua_State *L) { return Pnew(L,e); }
#define B(f)	static int L##f(lua_State *L) { \
  if (Pdelegate(L,"__" #f)) return 1; \
  return Pnew(L,l_mathop(c##f)(Z(1),Z(2))); }
#define F(f)	A(f,l_mathop(c##f)(Z(1)))
#endif
#define G(f)	static int L##f(lua_State *L) { lua_pushnumber(L,l_mathop(c##f)(Z(1))); return 1; }

static int Lnew(lua_State *L){			/** new(x,y) */
  /* set both parts directly: x + y*I adds y*0 to x, so new(1,inf) gave
     NaN+inf i and new(-0.0,0) gave +0 as real part */
  return Pset(L,O(1),O(2));
}
B(add)			/** __add(z,w) */
B(sub)			/** __sub(z,w) */
#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
H(neg)			/** __unm(z) */
#else
F(neg)			/** __unm(z) */
#endif
F(acos)			/** acos(z) */
F(acosh)		/** acosh(z) */
G(arg)			/** arg(z) */
F(asin)			/** asin(z) */
F(asinh)		/** asinh(z) */
F(atan)			/** atan(z) */
F(atanh)		/** atanh(z) */
F(conj)			/** conj(z) */
F(cos)			/** cos(z) */
F(cosh)			/** cosh(z) */
F(exp)			/** exp(z) */
G(imag)			/** imag(z) */
F(log)			/** log(z) */
#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
J(pow)			/** pow(z,w) */
#else
B(pow)			/** pow(z,w) */
#endif
F(proj)			/** proj(z) */
G(real)			/** real(z) */
F(sin)			/** sin(z) */
F(sinh)			/** sinh(z) */
F(sqrt)			/** sqrt(z) */
F(tan)			/** tan(z) */
F(tanh)			/** tanh(z) */

static const luaL_Reg R[] = {
  { "__add",	Ladd	},
  { "__div",	Ldiv	},
  { "__eq",	Leq	},
  { "__lanesclone", Llanesclone },
  { "__mul",	Lmul	},
  { "__sub",	Lsub	},
  { "__unm",	Lneg	},
  { "abs",	Labs	},
  { "acos",	Lacos	},
  { "acosh",	Lacosh	},
  { "arg",	Larg	},
  { "asin",	Lasin	},
  { "asinh",	Lasinh	},
  { "atan",	Latan	},
  { "atanh",	Latanh	},
  { "conj",	Lconj	},
  { "cos",	Lcos	},
  { "cosh",	Lcosh	},
  { "exp",	Lexp	},
  { "imag",	Limag	},
  { "log",	Llog	},
  { "new",	Lnew	},
  { "pow",	Lpow	},
  { "proj",	Lproj	},
  { "real",	Lreal	},
  { "sin",	Lsin	},
  { "sinh",	Lsinh	},
  { "sqrt",	Lsqrt	},
  { "tan",	Ltan	},
  { "tanh",	Ltanh	},
  { "tostring",	Ltostring},
  { "cmplx",	Lcmplx  },
  { NULL,	NULL	}
};

LUALIB_API int luaopen_lcomplex(lua_State *L){
  luaL_newmetatable(L,MYTYPE);
  luaL_setfuncs(L,R,0);
  lua_pushliteral(L,"_VERSION");			/** version */
  lua_pushliteral(L,MYVERSION);
  lua_settable(L,-3);
  lua_pushliteral(L,"__index");
  lua_pushvalue(L,-2);
  lua_settable(L,-3);
  lua_pushliteral(L,"I");			/** I */
#if defined(_MSC_VER) && !defined(__INTEL_LLVM_COMPILER)
  Pnew(L,ZERO,ONE);
#else
  Pnew(L,I);
#endif
  lua_settable(L,-3);
  lua_pushliteral(L,"__pow");			/** __pow(z,w) */
  lua_pushliteral(L,"pow");
  lua_gettable(L,-3);
  lua_settable(L,-3);
  lua_pushliteral(L,"__tostring");		/** __tostring(z) */
  lua_pushliteral(L,"tostring");
  lua_gettable(L,-3);
  lua_settable(L,-3);
  lua_pushliteral(L,"__cmplx");			/** __cmplx(re,im) */
  lua_pushliteral(L,"cmplx");
  lua_gettable(L,-3);
  lua_settable(L,-3);
  return 1;
}
