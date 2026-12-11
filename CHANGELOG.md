# Changelog

Every release of id3v2lib, newest first. The release notes on GitHub are taken from here.

## 2.2

No breaking changes to the API. Programs written for 2.1 compile and behave the same, except for the bugs listed below.

### Security

Tags come from files you don't control, and 2.1 trusted the sizes written in them. Upgrading is recommended for anything that reads untrusted files.

- Fixed a stack overflow when parsing text frames with a huge or zero size. Frame sizes are now checked against what is left in the tag (#55, #60)
- Fixed out of bounds reads with truncated files and with buffers shorter than a tag header (#62)
- Fixed tag corruption and crashes when reading, editing and saving malformed tags (#60)
- Fixed crashes when writing to or deleting the tag of a file that can't be opened (#64)
- `ID3v2_Tag_set_text_frame` ignores ids that aren't text frames, which used to corrupt memory when freeing the tag (#67)

### Added

- `ID3v2_Tag_add_binary_frame`, to add a frame of any type from its raw data (#61)
- UTF-8 and UTF-16 without BOM, the two encodings that only exist in ID3v2.4: `ID3v2_ENCODING_UTF8` and `ID3v2_ENCODING_UTF16_BE` (#60)
- `ID3v2_EMPTY_UNICODE_STR`. The old `EMPTY_UNICODE_STR` still works (#69)
- `ID3V2LIB_BUILD_TESTS` and `ID3V2LIB_BUILD_FUZZERS` CMake options. The tests are no longer built by default (#58, #73)

### Fixed

- Tags are written with padding again, and in place when they fit, instead of rewriting the whole file (#65)
- Parsing a tag with many frames no longer takes quadratic time (#63)
- Files are copied in blocks when the tag doesn't fit, which makes rewriting big files much faster (#64)
- Comments in ISO-8859-1 were written with a UTF-16 description, so other programs couldn't read them (#66)
- Frame flags in the compatibility layer, and sizes written on big endian hosts (#68)
- Unicode string termination and compatibility with more compilers (#55)
- `ID3v2_to_unicode` takes a `const char*` (#69)

### Build

- The library works as a CMake subproject: it no longer overrides the parent's options or paths, and it doesn't propagate its compile options or private headers to consumers (#52, #59, #70)
- The headers are installed into `include/id3v2lib-2.2`. 2.1 installed them into `include/id3v2lib-2.0`
- `make test` fails when the tests fail and rebuilds what changed (#73)
- CI runs the tests, the sanitizers and a fuzzer on every PR (#71, #73)

Thanks to @ZeunO8, @daleonov and @R-YaTian for their contributions.
