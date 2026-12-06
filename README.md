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

The orchestrator does not yet invoke the crawler; combining the libraries does
not change crawler execution or process callbacks.
Training and runner are not currently built and are not part of the facade.
