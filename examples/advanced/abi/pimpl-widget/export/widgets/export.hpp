#pragma once

// [snippet:export]
// Marks what the shared library makes visible to programs. The library
// is compiled with hidden visibility, so everything not marked stays
// inside it: no program can call it, so the library may change it freely.
// This is the GCC and Clang spelling for ELF systems such as Linux;
// Windows DLLs use __declspec(dllexport) and __declspec(dllimport).
// The preprocessor replaces each WIDGETS_API with this attribute, and
// visibility("default") means "export this", overriding the hidden
// default that the build sets for the library.
#define WIDGETS_API __attribute__((visibility("default")))
// [/snippet:export]
