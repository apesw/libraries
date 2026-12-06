# Libraries

Link the `neural_engine` CMake target and include `<neural_engine>` to use the
public core, model, and utility APIs together:

```cmake
target_link_libraries(my_target PRIVATE neural_engine)
```

The `core`, `models`, and `utils` targets are also available individually.
Data collection is part of `core` and is exposed by `<core>` or
`<datacollector>`. Existing CMake consumers can continue to link the
`datacollector` compatibility target.

When built standalone with `BUILD_TESTING=ON`, the libraries build runs its
tests automatically. When included by another project, tests are registered
but must be run by that project, for example with `ctest`.

The orchestrator does not yet invoke the crawler; combining the libraries does
not change crawler execution or process callbacks.
Training and runner are not currently built and are not part of the facade.

The experimental Python crawler can fetch a web page or Wikipedia search
results. It emits length-prefixed UTF-8 fields on standard output for a C++
bridge; it is not yet connected to `DataCollector` or `Orchestrator`. Website
traversal stays on the starting origin and checks `robots.txt` by default.
