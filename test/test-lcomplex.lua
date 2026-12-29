local c=require("lcomplex")
local cmplx = c.cmplx
local sqrt = c.sqrt
local i = c.I
local real = c.real
local imag = c.imag
local abs = c.abs

print("Getting library version ...")
print(c._VERSION)
print("Done\n")

print("Testing sqrt(-1) = i ...")
local z0=cmplx(-1)
assert(sqrt(z0) == i)
print("OK\n")

print("Testing real(i*i) = -1 ...")
assert(real(i*i) == -1.0)
print("OK\n")

print("Testing creation with z1 = new(3,4) ...")
local z1 = c.new(3,4)
assert(type(z1) == "userdata")
print("z1 = "..tostring(z1))
print("Done\n")

print("Testing creation with z2 = cmplx(5,6) ...")
local z2 = cmplx(5,6)
assert(type(z2) == "userdata")
print("z2 = "..tostring(z2))
print("Done\n")

print("Testing complex addition z1+z2 = 8+10i ...")
print("z1+z2 = "..tostring(z1+z2))
assert(real(z1+z2) == 8.0 and imag(z1+z2) == 10.0)
print("Done\n")

print("Testing complex subtraction z1-z2 = -2-2i ...")
print("z1-z2 = "..tostring(z1-z2))
assert(real(z1-z2) == -2.0 and imag(z1-z2) == -2.0)
print("Done\n")

print("Testing complex multiplication z1*z2 = -9+38i ...")
print("z1*z2 = "..tostring(z1*z2))
assert(real(z1*z2) == -9.0 and imag(z1*z2) == 38.0)
print("Done\n")

print("Testing complex division z1/z2 = 39/61+i*2/61 ...")
-- Smith's method: r = 5/6, n = 5*r+6, ((3*r+4)/n) + ((4*r-3)/n)i; the
-- last digit differs from 39/61 and 2/61
print("z1/z2 = "..tostring(z1/z2))
do
  local r = 5/6
  local n = 5*r + 6
  assert(real(z1/z2) == (3*r + 4)/n and imag(z1/z2) == (4*r - 3)/n)
  assert(math.abs(real(z1/z2) - 39/61) < 1e-15)
  assert(math.abs(imag(z1/z2) - 2/61) < 1e-15)
end
print("Done\n")

print("Testing complex exponentiation i^i = e^(-pi/2) ...")
-- https://www.wolframalpha.com/input/?i=i%5Ei
local eps = 2.22e-16	-- a.k.a. DBL_EPSILON
print("i^i  = "..tostring(i^i))
local diff = abs((i^i) - cmplx(math.exp(-math.pi/2)))
print("Diff = "..tostring(diff))
assert(diff < eps)
print("Done\n")

print("Testing complex negation -z1 = -3-4i ...")
print("-z1 = "..tostring(-z1))
assert(real(-z1) == -3.0 and imag(-z1) == -4.0)
print("Done\n")

print("Testing complex abs function abs(3+4i) = 5 ...")
print("abs(3+4i) = "..tostring(c.abs(z1)))
assert(c.abs(z1) == 5.0)
print("Done\n")


-- ----------------------------------------------------------------------------
-- Written-out formulas for '*' and '/' (the same as numlu): compared bit for
-- bit with the same formulas in plain Lua, where every operation is rounded
-- on its own

local function refmul(a, b, c, d)
  return a*c - b*d, a*d + b*c
end

local function refdiv(a, b, c, d)
  if math.abs(c) >= math.abs(d) then
    local r = d / c
    local n = c + d*r
    return (a + b*r) / n, (b - a*r) / n
  else
    local r = c / d
    local n = c*r + d
    return (a*r + b) / n, (b*r - a) / n
  end
end

-- equal bits; NaN only as "is NaN" (IEEE leaves its sign open)
local function same(x, y)
  if x ~= x then return y ~= y end
  return string.pack("<d", x) == string.pack("<d", y)
end

print("Testing 10^4 random products and quotients bit for bit ...")
do
  math.randomseed(42)
  local function rnd()
    return (2*math.random() - 1) * 10.0^math.random(-5, 5)
  end
  for _ = 1, 10000 do
    local a, b, c, d = rnd(), rnd(), rnd(), rnd()
    local z, w = cmplx(a, b), cmplx(c, d)
    local pr, pi = refmul(a, b, c, d)
    local qr, qi = refdiv(a, b, c, d)
    assert(same(real(z*w), pr) and same(imag(z*w), pi), "mul")
    assert(same(real(z/w), qr) and same(imag(z/w), qi), "div")
    assert(same(abs(z), math.sqrt(a*a + b*b)) or
           math.abs(abs(z) - math.sqrt(a*a + b*b)) <= 4e-16*abs(z), "abs")
  end
end
print("Done\n")

print("Testing special values (no post-processing after C99 annex G) ...")
do
  local inf, z = math.huge, nil
  z = cmplx(1, 0) / cmplx(0, 0)            -- nan + nan i
  assert(real(z) ~= real(z) and imag(z) ~= imag(z))
  z = cmplx(1, 0) * inf                    -- inf + nan i (0 * inf)
  assert(real(z) == inf and imag(z) ~= imag(z))
  z = cmplx(inf, 0) * cmplx(1, 0)          -- inf + nan i
  assert(real(z) == inf and imag(z) ~= imag(z))
  z = cmplx(1, 1) / cmplx(inf, 0)          -- 0 + 0i
  assert(same(real(z), 0.0) and same(imag(z), 0.0))
  assert(abs(cmplx(inf, 0/0)) == inf)      -- hypot: Inf wins over NaN
end
print("Done\n")

print("Testing new() and cmplx() with inf, NaN and signed zero ...")
-- both parts are taken over unchanged (new() up to 1.2.0 computed x + y*I)
do
  local inf, nan = math.huge, 0/0
  local cases = {
    {1, inf}, {inf, 1}, {-inf, -inf}, {inf, -inf},
    {nan, 1}, {1, nan}, {nan, nan},
    {-0.0, 0.0}, {0.0, -0.0}, {-0.0, -0.0}, {-0.0, inf},
  }
  for _, t in ipairs(cases) do
    for _, f in ipairs{c.new, cmplx} do
      local z = f(t[1], t[2])
      assert(same(real(z), t[1]) and same(imag(z), t[2]),
             string.format("(%g, %g)", t[1], t[2]))
    end
  end
  assert(same(real(c.new(-0.0)), -0.0) and same(imag(c.new(-0.0)), 0.0))
  assert(same(real(c.new()), 0.0) and same(imag(c.new()), 0.0))
end
print("Done\n")

print("Testing tostring() ...")
do
  local inf, nan = math.huge, 0/0
  local cases = {
    {0, 0, "0.0"}, {2, 0, "2.0"}, {0, 1, "i"}, {0, -1, "-i"}, {0, 2, "2.0i"},
    {1, 1, "1.0+i"}, {1, -1, "1.0-i"}, {3, 4, "3.0+4.0i"},
    {3, -4, "3.0-4.0i"}, {1, inf, "1.0+infi"}, {1, -inf, "1.0-infi"},
    -- NaN has no sign (up to 1.2.1 "1.0nani", "1.0-nani" or "nannani")
    {1, nan, "1.0+nani"}, {1, -nan, "1.0+nani"}, {nan, 1, "nan+i"},
    {nan, nan, "nan+nani"}, {-nan, 0, "nan"}, {0, -nan, "nani"},
  }
  for _, t in ipairs(cases) do
    local s = tostring(cmplx(t[1], t[2]))
    assert(s == t[3], s .. " instead of " .. t[3])
  end
end
print("Done\n")

print("Testing conj(3+4i) = 3-4i ...")
assert(c.conj(z1) == cmplx(3, -4))
print("Done\n")

print("Testing delegation to the other operand ('z * A') ...")
do
  local mt = {}
  local function op(name)
    return function(x, y) return {name, x, y} end
  end
  for _, e in ipairs{"add", "sub", "mul", "div", "pow"} do
    mt["__" .. e] = op(e)
  end
  mt.__eq = function() return "yes" end
  local A = setmetatable({}, mt)
  local r = z1 * A
  assert(r[1] == "mul" and r[2] == z1 and r[3] == A)
  r = A * z1                               -- A's own metamethod anyway
  assert(r[1] == "mul" and r[2] == A and r[3] == z1)
  assert((z1 + A)[1] == "add" and (z1 - A)[1] == "sub")
  assert((z1 / A)[1] == "div" and (z1 ^ A)[1] == "pow")
  assert(c.pow(z1, A)[1] == "pow")
  -- __eq between two userdata: an io file has no __eq, so false
  assert((z1 == io.stdout) == false)
  -- a foreign value without the metamethod still raises an error
  assert(not pcall(function() return z1 * {} end))
  assert(not pcall(function() return z1 * "2" end))
end
print("Done\n")

print("Testing transfer between lanes (__lanesclone) ...")
local ok, lanes = pcall(require, "lanes")
if not ok then
  print("Skipped: lanes not found\n")
else
  lanes = lanes.configure()
  local lc = lanes.require "lcomplex"
  local z = lc.cmplx(1.5, -2.25)
  local h = lanes.gen("*", { required = { "lcomplex" } }, function(v)
    local lcx = require "lcomplex"
    return v * lcx.I, lcx.cmplx(7, 8)
  end)(z)
  local r1, r2 = h[1], h[2]
  assert(lc.real(r1) == 2.25 and lc.imag(r1) == 1.5)
  assert(r2 == lc.cmplx(7, 8))
  local linda = lanes.linda()
  linda:send("k", z)
  local _, back = linda:receive("k")
  assert(back == z and rawequal(back, z) == false)
  print("Done\n")
end
