# lcomplex

Complex numbers for Lua, with operators and the usual mathematical functions. `lcomplex` is based on [lcomplex 1.0.0](https://web.tecgraf.puc-rio.br/~lhf/ftp/lua/#lcomplex) by Luiz Henrique de Figueiredo. It runs on Windows and Linux. The version for Windows is part of [OneLuaPro](https://github.com/OneLuaPro).

```lua
local complex = require "lcomplex"

local z = complex.new(3, 4)
print(z)                     --> 3.0+4.0i
print(z * complex.I)         --> -4.0+3.0i
print(complex.abs(z))        --> 5.0
print(complex.sqrt(-4))      --> 2.0i
```

## Creating complex numbers

| Function or value | Result                                                       |
| ----------------- | ------------------------------------------------------------ |
| `new([x [, y]])`  | the complex number `x + yi`; a missing part is 0             |
| `cmplx([x [, y]])` | the same, named after the function of Fortran; `nil` as an argument and more than two arguments are errors |
| `I`               | the imaginary unit `i`                                       |

```lua
local complex = require "lcomplex"

local a = complex.new()         -- 0
local b = complex.new(2)        -- 2
local c = complex.new(2, 3)     -- 2+3i
local d = complex.cmplx(2, 3)   -- 2+3i
local e = 2 + 3 * complex.I     -- 2+3i
```

Both functions take the real and the imaginary part over unchanged, including `inf`, `nan` and signed zeros. The expression with `I` calculates instead, so use `new` or `cmplx` for such values.

A complex number is a userdata and never changes. Its parts have the precision of Lua's floats, normally `double`; the module can also be built for a Lua with `float` or `long double`.

## Operators

| Operator          | Meaning                                             |
| ----------------- | --------------------------------------------------- |
| `z + w`, `z - w`  | sum, difference                                     |
| `z * w`, `z / w`  | product, quotient, see [Arithmetic](#arithmetic-and-special-values) |
| `z ^ w`           | power, the same as `pow(z, w)`                      |
| `-z`              | negation                                            |
| `z == w`          | `true` if both parts are equal                      |
| `tostring(z)`     | text such as `3.0+4.0i`; a part that is 0 is left out; NaN is always `nan`, e.g. `1.0+nani` |

One of the two operands may be an ordinary number. Strings are not converted, they are an error.

Lua itself decides that a userdata and a number are never equal: `complex.new(2) == 2` is `false`. Compare with `complex.new(2) == complex.new(2)` or `complex.real(z) == 2`. Complex numbers have no order, so `<` and `<=` are errors.

## Functions

Each function takes a complex or an ordinary number. The functions are also methods: `z:abs()` is the same as `complex.abs(z)`.

### Parts of a number

These functions return an ordinary number, except `conj` and `proj`.

| Function  | Result                                                   |
| --------- | -------------------------------------------------------- |
| `real(z)` | real part                                                |
| `imag(z)` | imaginary part                                           |
| `abs(z)`  | absolute value                                           |
| `arg(z)`  | angle in radians, from -π to π                           |
| `conj(z)` | conjugate, the imaginary part changes its sign           |
| `proj(z)` | projection onto the Riemann sphere: `z`, but every infinite value becomes `inf` |

### Powers and logarithm

| Function    | Result                                                 |
| ----------- | ------------------------------------------------------ |
| `exp(z)`    | e to the power of `z`                                  |
| `log(z)`    | natural logarithm, imaginary part from -π to π         |
| `sqrt(z)`   | square root, the one with a real part of 0 or more     |
| `pow(z, w)` | `z` to the power of `w`                                |

### Trigonometric and hyperbolic functions

| Function                          | Inverse                              |
| --------------------------------- | ------------------------------------ |
| `sin(z)`, `cos(z)`, `tan(z)`      | `asin(z)`, `acos(z)`, `atan(z)`      |
| `sinh(z)`, `cosh(z)`, `tanh(z)`   | `asinh(z)`, `acosh(z)`, `atanh(z)`   |

```lua
local complex = require "lcomplex"

local z = complex.new(2, 3)
print(string.format("%.6f", complex.cosh(z):real()))   --> -3.724546
print(string.format("%.6f", z:cosh():imag()))          --> 0.511823
```

### Other names

| Name          | Meaning                                                  |
| ------------- | -------------------------------------------------------- |
| `tostring(z)` | the text that Lua's `tostring(z)` returns                |
| `_VERSION`    | name and version of the module, e.g. `lcomplex 1.2.2`    |

The functions of this chapter, except `real`, `imag`, `abs` and `conj`, come from the C library of the compiler. The last digits, and the results of `pow` with the base 0, can therefore differ between Windows and Linux.

## Arithmetic and special values

`*` and `/` are computed with written-out formulas on every compiler, not with the C99 operators on complex types, whose routine depends on the compiler and its switches. Every operation is rounded on its own; the build switches off contraction to FMA and stops on fast-math. This gives the same bits as the complex kernels of numlu.

- Multiplication: `(a+bi)(c+di) = (ac-bd) + (ad+bc)i`
- Division by Smith's method: if `|c| >= |d|`, then `r = d/c`, `n = c + d*r` and the result is `(a + b*r)/n + ((b - a*r)/n)i`, otherwise `r = c/d`, `n = c*r + d` and the result is `(a*r + b)/n + ((b*r - a)/n)i`
- `abs(z)` is `hypot(real(z), imag(z))`
- A real number acts as `x + 0i` in the same formulas.

Inf and NaN are not post-processed after C99 annex G, so results can differ there from C99 and NumPy: `(1+0i)/(0+0i)` gives `nan+nan i`, `(1+0i) * math.huge` gives `inf+nan i`. Near the largest double or the subnormals Smith's method can overflow or underflow, as in NumPy.

## Use with other types

If an operand of `+`, `-`, `*`, `/`, `^` or `==` is neither a number nor a complex number but a table or userdata with the same metamethod, lcomplex calls that metamethod with both operands in their original order. So `z * A` works for an array `A` of another module (e.g. numlu) that knows complex scalars. Without such a metamethod a complex number is never equal to a foreign value.

## Use with lanes

Complex numbers can be passed between lanes and through lindas; they are copied. Load the module with `lanes.require "lcomplex"` or list it in `required` of the lane generator.

```lua
local lanes = require "lanes".configure()
local complex = lanes.require "lcomplex"

local square = lanes.gen("*", { required = { "lcomplex" } }, function(z)
   return z * z
end)
print(square(complex.new(1, 2))[1])   --> -3.0+4.0i
```

## Building

The module needs Lua from [OneLuaPro/lua](https://github.com/OneLuaPro/lua) and CMake; `CMakeLists.txt` lists the commands for Windows and Linux. pandoc makes `lcomplex.html` from this file. It is required on Windows and optional on Linux.

`test/test-lcomplex.lua` tests the module, it is also in the documentation folder of the installation.

## License

lcomplex is under the MIT license, see [LICENSE](https://github.com/OneLuaPro/lcomplex/blob/master/LICENSE).
