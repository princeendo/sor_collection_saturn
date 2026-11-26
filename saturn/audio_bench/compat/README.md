Minimal C++ standard header shims for building ymfm with Yaul (EXP-0028).

Yaul's `sh2eb-elf-g++` has no C++ standard library headers. ymfm's YM2612
path needs only the pieces here: C library wrappers, `std::min`, `std::max`,
`std::fill_n`, `std::array`, `std::unique_ptr` / `std::make_unique`, a
`std::string` built from a C string, and a `std::vector` with `push_back`,
`resize`, `size`, `empty` and indexing. They are not general implementations.
