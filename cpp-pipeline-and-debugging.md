# C++ Compilation Pipeline & Debugging — Notes

> Conversation summary, 2026-06-13. Context: a C programmer moving to C++ for an SDL
> card game, wanting to understand the build pipeline, how OOP lowers to assembly, and
> how to debug C++ given existing fluency with gdb + valgrind.
> Opinions are mine and flagged as **[opinion]**.

---

## 1. Compilation & linking model

**Key point: C++ uses the exact same build model as C.** Preprocess → compile each
translation unit (`.cpp`) to an object file (`.o`) → assemble → link the `.o`s +
libraries into an executable. Same object format, same linker. ~90% of C knowledge
transfers directly. Only three things are genuinely new.

### Name mangling
- C: function `foo` → symbol `foo` (one name → no overloading).
- C++: the full signature is encoded into the symbol so overloads/namespaces/class
  scope coexist:
  ```
  foo(int)       -> _Z3fooi
  foo(double)    -> _Z3food
  Card::print()  -> _ZN4Card5printEv
  ```
- Consequences that bite:
  - **Link with `g++`/`clang++`, not `gcc`/`clang`** (otherwise libstdc++ is missing → undefined references).
  - `undefined reference to 'Card::print()'` ≈ method declared but never defined, or its `.cpp` wasn't compiled/linked.
  - Calling C from C++ → wrap in `extern "C"` to suppress mangling (SDL headers already do this).
  - Inspect symbols: `nm card.o | c++filt`.

### One Definition Rule (ODR) / where code lives
- Class **definitions** → headers (every user must see the layout).
- Method **definitions** → exactly one `.cpp` program-wide.
- Exceptions that live in headers: `inline` functions and **all templates** (the body must be visible to instantiate).
- Include guards / `#pragma once`, same as C.

---

## 2. How OOP lowers to assembly

The big realization: **C++ OOP is mostly patterns a C programmer already hand-rolls; the compiler just writes the boilerplate.**

- **A class is a struct.** Object layout = data members in declaration order, with the
  same padding/alignment rules as C. Member functions are *not* stored in the object.
- **A non-virtual method is a free function with a hidden `this` first parameter.**
  `c.print()` compiles to literally `Card_print(&c)`. Zero overhead, zero magic; at
  `-O2` tiny methods inline away to nothing.
- **Virtual functions = the function-pointer-table pattern.** The compiler adds a
  hidden `vptr` (first member) pointing to a per-class **vtable** (array of function
  pointers). A virtual call = load vptr → index slot → indirect call. This is the
  *only* OOP feature with real runtime cost — and it's identical to the
  struct-of-function-pointers dispatch you'd write by hand in C.
- **Constructors/destructors are functions auto-called at known points.** Destructor at
  scope exit → **RAII** (e.g. a `Texture` class whose dtor calls `SDL_DestroyTexture`
  can't leak).
- **Templates = type-checked code generation.** `vector<Card>` and `vector<int>` stamp
  out separate concrete code at compile time. Cost is compile time + binary size, not runtime.

### Seeing the translation yourself
- **godbolt.org (Compiler Explorer)** — paste C++, get color-mapped annotated assembly live. Best tool for this exact goal. **[opinion: the single best way to build intuition for C++ → asm.]**
- Local: `g++ -S -O0 file.cpp` (asm), `g++ -O0 -c && objdump -drC file.o` (`-C` demangles), `nm file.o | c++filt`.
- Compare `-O0` vs `-O2` to watch non-virtual methods inline away — proving "OOP" is largely a compile-time fiction over plain structs + functions.

---

## 3. Build setup (for reference)

- Compiler: `g++` (or `clang++`). Each `.cpp` → `.o` → linked, just like C.
- Minimal Makefile:
  ```make
  CXX      = g++
  CXXFLAGS = -std=c++20 -Wall -g $(shell pkg-config --cflags sdl2)
  LDFLAGS  = $(shell pkg-config --libs sdl2)
  SRC      = $(wildcard src/*.cpp)
  OBJ      = $(SRC:.cpp=.o)

  game: $(OBJ)
  	$(CXX) $(OBJ) -o $@ $(LDFLAGS)
  %.o: %.cpp
  	$(CXX) $(CXXFLAGS) -c $< -o $@
  clean:
  	rm -f $(OBJ) game
  ```

---

## 4. Debugging tools

### gdb — already works on C++; the features worth turning on
- Auto-demangles backtraces.
- **STL pretty-printers** (ship with libstdc++): `print myVec` shows contents, not guts.
- **`catch throw`** — break the instant an exception is thrown. C has no equivalent; most useful C++-only feature.
- Method breakpoints: `break Card::draw`, `rbreak Card::` (all methods), overload disambiguation.
- Ties to the vtable discussion: `info vtbl obj`, `ptype obj`, `set print object on` (show a base pointer's dynamic type).
- `skip -gfi /usr/include/c++/*` — stop `step` from diving into `std::` internals.

### Sanitizers — the real upgrade (ship with g++/clang++, no install)
```sh
g++ -std=c++20 -g -O1 -fsanitize=address,undefined *.cpp -o game
```
- **ASan**: use-after-free, heap/stack/global overflow, mismatched `new`/`delete`, leaks. Reports at the instant of corruption with a clean stack; ~2x slowdown (vs valgrind's ~20x).
- **UBSan**: signed overflow, null deref, bad shifts/casts; `-fsanitize=vptr` catches virtual calls through a destroyed/wrong-type object.
- **TSan** (`-fsanitize=thread`, separate from ASan) for data races if the game threads.

### valgrind
- Same memcheck as C; detects new/delete mismatches.
- **The one thing ASan can't do that valgrind can: detect reads of uninitialized memory** (`--track-origins=yes`). That's its remaining edge.

### Static analysis (zero runtime)
- `g++ -fanalyzer file.cpp` — leaks, double-free, null paths at compile time.
- `clang-tidy file.cpp -- -std=c++20` — bug-prone patterns + modernization hints.

---

## 5. Verified state of this machine (probed 2026-06-13)

| Tool | Status |
|---|---|
| `gdb` | ✅ installed |
| `g++` | ✅ 13.3.0 (full sanitizers, `-fanalyzer`, C++23) |
| `clang++` / `clang-tidy` | ✅ installed |
| `c++filt` | ✅ installed |
| ASan + UBSan | ✅ build & link OK |
| `-fanalyzer` | ✅ available |
| **`valgrind`** | ❌ NOT installed (`sudo apt install valgrind` if you want it) |
| `lldb`, `cppcheck` | ❌ not installed (not needed) |

---

## 6. Debugging mental model

**The one hard prerequisite:** build with `-O0 -g` (or `-Og`). Otherwise breakpoints,
watchpoints, and `print` silently lie (`<optimized out>`, missed breakpoints).
Sanitizers also need `-g` for usable traces.

**Three mental shifts from C:**
1. The crash is farther from the bug — dtors fire automatically at `}`, and plain lines
   hide constructor/copy/move calls. (Why you now run sanitizers first: they catch the
   corruption at its source.)
2. One source line = many calls — make `next` the default; `step` is deliberate.
3. Backtraces are long/noisy (template + STL frames); your frame is usually the first
   one in a file you wrote.

**Escalation ladder (don't lead with the fancy tools):**
1. Compile `-Wall -Wextra` and actually read the warnings.
2. Run the sanitizer build — often it just names the bug + line.
3. Then gdb to inspect live state (existing breakpoint/print/watch skills, unchanged).
4. `catch throw` if an exception is the culprit.

---

## My opinions (explicit)

- **[opinion] Sanitizers (`-fsanitize=address,undefined`) are the highest-leverage tool
  for a C→C++ dev.** They replace ~90% of valgrind reflexes, run ~10x faster, and point
  at the exact line. Keep a permanent debug build with them on.
- **[opinion] valgrind is now a niche tool** — worth installing only for its
  uninitialized-read detection, which sanitizers (in GCC) can't do.
- **[opinion] godbolt is the best learning tool in this whole space** for understanding
  how C++ becomes assembly. Use it before trusting any mental model of "is this cheap?"
- **[opinion] gdb needs no replacement** — your existing skills transfer; just add
  `catch throw` and let pretty-printers do the parsing you used to script by hand.
- **[opinion] `-O0 -g` for dev, optimized for release, as two separate builds** is the
  single most important habit; nearly every "my debugger is broken" issue is really an
  optimization flag.
- **[opinion] C++ OOP is "zero-cost except vtables."** Treat non-virtual methods as free
  functions with a hidden `this`, and reserve `virtual` for where you genuinely need
  runtime polymorphism — it's the only construct that costs anything at runtime.
- **[opinion] Don't pre-learn a command catalog.** The C workflow
  (breakpoint → print → work backwards) is already the correct C++ workflow. Add tools
  the day a bug makes you want them.
