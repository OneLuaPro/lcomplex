# lcomplex
Lua complex numbers support module - based on `lcomplex`  (https://web.tecgraf.puc-rio.br/~lhf/ftp/lua/ar/lcomplex-100.tar.gz) and extended for MSVC compilers with limited `complex.h` support. The numerical precision (double, float, or long double) automatically scales with the settings in `luaconf.h`.

## Creation of Complex Numbers

Complex numbers in Lua are created as `userdata`.

```lua
local c = require("lcomplex")
local z0 = c.new()	-- inits to (0+0i)
local z1 = c.new(2)	-- inits to (2+0i)
local z2 = c.new(2,3)	-- inits to (2+3i)
```

As an extension to the original `lcomplex` module, the function `cmplx()` is introduced, which mimics the corresponding, classical Fortran function with the same name and behaves essentially in the same way as `new()`.

Both functions take the real and imaginary part over unchanged, including `inf`, `NaN` and signed zeros (`new()` up to version 1.2.0 computed `x + y*I`, so `new(1, math.huge)` gave `NaN+inf i`).

```lua
local c = require("lcomplex")
local cmplx = c.cmplx
local z0 = cmplx(2,3)	-- inits to (2+3i)
```

## Available Operators

```lua
local c = require("lcomplex")
local cmplx = c.cmplx
local i = c.I

local z1 = cmplx(3,4)
local z2 = cmplx(5,6)

-- Addition
local sum = z1 + z2
-- Subtraction
local sub = z1 - z2
-- Multiplication
local mul = z1 * z2
-- Division
local div = z1 / z2
-- Exponentiation
local expo = i^i
-- Negation
local neg = -z1
-- Equality
print(z1 == z2)
-- Print as String
print(tostring(z1))
```

## Available Functions

```lua
atan(z)      log(z)      sqrt(z)     tanh(z)
abs(z)       atanh(z)    pow(z,w)  
acos(z)      conj(z)     proj(z) 
acosh(z)     cos(z)      real(z)  
arg(z)       cosh(z)     sin(z) 
asin(z)      exp(z)      sinh(z)
asinh(z)     imag(z)     tan(z)
```

Example:

```Lua
local c = require("lcomplex")
local z0 = c.cmplx(2,3)
print(tostring(c.cosh(z0)))

-- Result:
-- -3.7245455049153+0.51182256998738i
```

## Arithmetic and Special Values

`*` and `/` are computed with written-out formulas on every compiler, not
with the C99 operators on complex types, whose routine depends on the
compiler and its switches. Every operation is rounded on its own; the
build switches off contraction to FMA and stops on fast-math. This gives
the same bits as the complex kernels of numlu.

- Multiplication: `(a+bi)(c+di) = (ac-bd) + (ad+bc)i`
- Division by Smith's method: if `|c| >= |d|`, then `r = d/c`,
  `n = c + d*r` and the result is `(a + b*r)/n + ((b - a*r)/n)i`,
  otherwise `r = c/d`, `n = c*r + d` and the result is
  `(a*r + b)/n + ((b*r - a)/n)i`
- `abs(z)` is `hypot(real(z), imag(z))`
- A real number acts as `x + 0i` in the same formulas.

Inf and NaN are not post-processed after C99 annex G, so results can
differ there from C99 and NumPy: `(1+0i)/(0+0i)` gives `nan+nan i`,
`(1+0i) * math.huge` gives `inf+nan i`. Near the largest double or the
subnormals Smith's method can overflow or underflow, as in NumPy.

## Use with Other Types

If an operand of `+`, `-`, `*`, `/`, `^` or `==` is neither a number nor a
complex number but a table or userdata with the same metamethod, lcomplex
calls that metamethod with both operands in their original order. So
`z * A` works for an array `A` of another module (e.g. numlu) that knows
complex scalars. A complex number is never equal to a foreign value.

## Use with Lanes

Complex numbers can be passed between lanes and through lindas; they are
copied (`__lanesclone`). Load the module with `lanes.require "lcomplex"` or
list it in `required` of the lane generator.

## License

See https://github.com/OneLuaPro/lcomplex/blob/master/LICENSE.
