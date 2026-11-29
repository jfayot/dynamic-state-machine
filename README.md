# Dynamic State Machine

[![GitHub release](https://img.shields.io/github/v/release/jfayot/dynamic-state-machine)](https://github.com/jfayot/dynamic-state-machine/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-yellow.svg)](LICENSE)
[![Tests](https://github.com/jfayot/dynamic-state-machine/actions/workflows/tests.yml/badge.svg)](https://github.com/jfayot/dynamic-state-machine/actions/workflows/tests.yml)
[![codecov](https://codecov.io/gh/jfayot/dynamic-state-machine/branch/main/graph/badge.svg)](https://codecov.io/gh/jfayot/dynamic-state-machine)

Dynamic State Machine (DSM) is a header-only C++17 library for building state
machines at runtime. Define states and transitions in code, then process typed
events without adding a code-generation step or a non-standard dependency.

## Features

- Flat or state-enclosed machine definitions
- Hierarchical states, orthogonal regions, and final states
- Entry, exit, and transition actions
- Guarded, internal, external, and self transitions
- Shallow and deep state history
- Event processing, posting, and deferral
- Optional shared storage
- State visitors and active-state inspection
- Exception handling
- Header-only, cross-platform C++17
- No dependencies beyond the C++ standard library

## Quick start

![The initial state Off transitions to On on Switch](resources/quick_start.png)

Create a machine with two states and one event:

```cpp
#include <cassert>
#include <iostream>

#include <dsm/dsm.hpp>

using namespace dsm;

struct Switch : Event<Switch> {};

struct Light : StateMachine<Light> {};
struct Off : State<Off, Light> {};
struct On : State<On, Light> {};

int main()
{
    Light light;

    light.addState<Off, Entry>();
    light.addState<On>();
    light.addTransition<Off, Switch, On>();

    light.start();
    assert(light.checkStates<Off>());

    light.processEvent(Switch{});
    assert(light.checkStates<On>());

    std::cout << light << '\n';
}
```

`Entry` marks the initial state. After `start()`, `processEvent()` selects an
eligible transition and updates the active state.

Calls to `processEvent()`, `postEvent()`, and `transit()` from a callback
queue work for the outer dispatch. Posted work runs in submission order after
the current transition completes. During `start()`, work posted by entry
callbacks waits until all initial regions are active. `deferEvent()` keeps
unhandled events for later dispatch, and `clear()` discards queued work.

## Add DSM to a CMake project

DSM exposes the `dsm::dsm` interface target and propagates its C++17
requirement to consumers.

### Use an installed package

Install DSM once:

```sh
cmake -S . -B build \
  -DBUILD_DSM_EXAMPLES=OFF \
  -DBUILD_DSM_TESTS=OFF \
  -DCMAKE_INSTALL_PREFIX=/path/to/dsm
cmake --build build --target install
```

Then consume it from another project:

```cmake
cmake_minimum_required(VERSION 3.16)
project(my_project LANGUAGES CXX)

find_package(dsm 0.1.1 REQUIRED)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE dsm::dsm)
```

Configure the consuming project with
`-DCMAKE_PREFIX_PATH=/path/to/dsm` if the installation prefix is not in
CMake's default search path.

### Fetch it with CPM.cmake

If your project already uses [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake):

```cmake
CPMAddPackage("gh:jfayot/dynamic-state-machine@0.1.1")

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE dsm::dsm)
```

## Definition styles

The quick-start example uses the flat style: the machine is assembled by
calling `addState()` and `addTransition()`. See
[`minimal_flat.cpp`](examples/minimal_flat.cpp) for the complete example.

DSM also supports an enclosed style, where each type declares its own
configuration:

```cpp
#include <dsm/dsm.hpp>

struct Machine;
struct Switch : dsm::Event<Switch> {};
struct On : dsm::State<On, Machine> {};

struct Off : dsm::State<Off, Machine> {
    dsm::TTransitions getTransitions() override
    {
        return {createTransition<Switch, On>()};
    }
};

struct Machine : dsm::StateMachine<Machine> {
    dsm::TStates getStates() override
    {
        return {createState<Off, dsm::Entry>(), createState<On>()};
    }
};

int main()
{
    Machine machine;
    machine.setup();
    machine.start();
}
```

See [`minimal_enclosed.cpp`](examples/minimal_enclosed.cpp) for a runnable
version.

## Examples

### Minimal machine

![Initial state s0 transitions to s1 on e1](resources/basic.png)

[Flat C++](examples/minimal_flat.cpp) ·
[Enclosed C++](examples/minimal_enclosed.cpp) ·
[PlantUML](resources/basic.puml)

### Entry and exit actions

![Transition on e1 runs onExit in s0 and onEntry in s1](resources/entry_exit_actions.png)

[C++](examples/entry_exit_actions.cpp) · [PlantUML](resources/entry_exit_actions.puml)

### Transition action

![Transition from s0 to s1 on e1 runs onEvent1](resources/transition_action.png)

[C++](examples/transition_action.cpp) · [PlantUML](resources/transition_action.puml)

### Transition guard

![Transition from s0 to s1 on e1 runs onEvent1 when the guard accepts the event](resources/transition_guard.png)

[C++](examples/transition_guard.cpp) · [PlantUML](resources/transition_guard.puml)

You can also pass copyable lambdas, free functions, or `std::function` objects
when registering a transition. Both callbacks receive the event by const
reference. The action returns `void` and the guard returns `bool`.

```cpp
bool enabled = true;
sm.addTransition<s0, e1, s1>(
    [](const e1& event) { std::cout << event.name() << '\n'; },
    [enabled](const e1& event) { return enabled && event.guard_flag; });
```

Pass `nullptr` for the action to register a guard-only transition. In an
enclosed definition, use `createTransition<Event, Destination>(action, guard)`
inside `getTransitions()`.

### Internal self transition

![Event e1 runs onEvent1 within s0](resources/self_transition.png)

[C++](examples/self_transition.cpp) · [PlantUML](resources/self_transition.puml)

### Composite state

![Composite state s0 starts in nested state s1 and moves to s2 on e1](resources/composite_state.png)

[C++](examples/composite_state.cpp) · [PlantUML](resources/composite_state.puml)

### Shallow history

![Re-entering s1 through H restores its last direct child](resources/shallow_history.png)

[C++](examples/shallow_history.cpp) · [PlantUML](resources/shallow_history.puml)

### Deep history

![Re-entering s1 through H star restores the nested active states](resources/deep_history.png)

[C++](examples/deep_history.cpp) · [PlantUML](resources/deep_history.puml)

### Orthogonal regions

![Composite state s0 contains two regions with independent transitions](resources/orthogonal_regions.png)

[C++](examples/orthogonal_regions.cpp) · [PlantUML](resources/orthogonal_regions.puml)

### Final state

![Finish moves the workflow from Running to the final state Done](resources/final_state.png)

`Finish` enters `Done`. At that point `completed()` is true, and the final
state remains available for inspection until `stop()`.

[C++](examples/final_state.cpp) · [PlantUML](resources/final_state.puml)

Regenerate the diagrams with `plantuml -tpng -nometadata -Sdpi=144 resources/*.puml`.

## Build and test

Requirements:

- A C++17 compiler
- CMake 3.20 or newer
- Internet access during the first configure, while CMake downloads its build
  dependencies

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The default standalone build includes tests and all examples. Use
`-DBUILD_DSM_TESTS=OFF` or `-DBUILD_DSM_EXAMPLES=OFF` to disable either group.

## License

Dynamic State Machine is available under the [MIT License](LICENSE).
