
![logo](logo.png)

> Click [here](https://github.com/larsbs/id3v2lib/blob/d8c9f3ff27dbf82d8136550efd8de334d688e21e/README.md) to view the docs for version 1.0.

id3v2lib is a library written in C to read and edit id3 tags from mp3 files. It's focused on the ease of use.

It is licensed under a BSD License. See [LICENSE](LICENSE) for details.

## Table Of Contents

- [Table Of Contents](#table-of-contents)
- [What Can It Do?](#what-can-it-do-)
- [Building and Installing](#building-and-installing)
  * [Building Using GNU Make in UNIX Systems](#building-using-gnu-make-in-unix-systems)
  * [Building Using CMake](#building-using-cmake)
- [Usage](#usage)
- [API](#api)
  * [File Functions](#file-functions)
  * [Tag Functions](#tag-functions)
    + [Getter Functions](#getter-functions)
    + [Setter Functions](#setter-functions)
    + [Delete Functions](#delete-functions)
- [Examples](#examples)
    + [Load Tags](#load-tags)
    + [Edit Tags](#edit-tags)
    + [Delete Tags](#delete-tags)
- [Extending Functionality](#extending-functionality)
    + [Read New Frames](#read-new-frames)
    + [Edit New Frames](#edit-new-frames)
    + [Add Binary Frames](#add-binary-frames)
- [Compatibility Layer](#compatibility-layer)
- [Projects](#projects)
- [Copyright](#copyright)
- [Questions?](#questions-)

## What Can It Do?

id3v2lib can read and edit id3 v2.3 and v2.4 tags from mp3 files. However, it's not compatible with id3v1 tags. By default, it can read and edit a small subset of well known tags. Specifically:

* Title
* Album
* Artist
* Album Artist
* Comment
* Genre
* Year
* Track
* Disc Number
* Album Cover

However, the library can be extended in a very easy way, to read all the tags available.

## Building and Installing

### Building Using GNU Make in UNIX Systems

To build the library using Make, simply cd into the project's folder and run:

```bash
$ make
```

After the building step is finished, you'll find the compiled library inside the `lib` folder.

### Building Using CMake

It's possible to use CMake 3.1+ to build id3v2lib on most platforms. To build and install the library, navigate into the project's directory and then run the following commands:

```bash
$ mkdir build && cd build
$ cmake ..
$ cmake --build .
$ cmake --install .
```

It's possible that *su* privileges will be needed for the installation step.

> By default a **static version** of the library will be generated. However, If a shared library is required, the output library type can be easily toggled with `-DBUILD_SHARED_LIBS=ON` or `-DBUILD_SHARED_LIBS=OFF`

> The tests are not built by default. To build them, pass `-DID3V2LIB_BUILD_TESTS=ON` and run them with `ctest --output-on-failure` from the build directory.

> A [libFuzzer](https://llvm.org/docs/LibFuzzer.html) target for the tag parser can be built with `-DID3V2LIB_BUILD_FUZZERS=ON`. It requires clang, and it's run with `./fuzz/tag_fuzzer` from the build directory.

## Usage

Include the main header of the library:

```C
#include <id3v2lib.h>

int main(int argc, char* argv[])
{
  // Etc..
}
```

And then, link against the library during compilation. If it was built using Make, from the project's folder:

```bash
$ gcc -o example example.c -I./include -L./lib -lid3v2
```

If it was installed using CMake, where `/usr/local` is the default install prefix:

```bash
$ gcc -o example example.c -I/usr/local/include/id3v2lib-2.2 -L/usr/local/lib -lid3v2lib
```

## API

Every intended public facing function or type is prefixed with `ID3v2_` to help with autocompletion, prevent conflicts and make identifying wich functions belong to the public API and which functions belong to the internal API easier.

### File Functions

These functions interacts directly with the file to edit:

* `ID3v2_TagHeader* ID3v2_read_tag_header(const char* file_name)`
* `ID3v2_Tag* ID3v2_read_tag(const char* file_name)`
* `void ID3v2_write_tag(const char* file_name, ID3v2_Tag* Tag)`
* `void ID3v2_delete_tag(const char* file_name)`

Alternatively, there's another set of functions that will take a buffer as an argument instead of a file name in case that's preferred/needed:

 * `ID3v2_TagHeader* ID3v2_read_tag_header_from_buffer(const char* buffer)`
 * `ID3v2_Tag* ID3v2_read_tag_from_buffer(const char* buffer, const int size)`
 * `char* ID3v2_write_tag_to_buffer(ID3v2_Tag* tag, int* buffer_size)`

The buffer that `ID3v2_write_tag_to_buffer` returns has to be freed. It's `NULL` if the tag couldn't be written.

### Tag Functions

These functions interacts with the different frames found in the tag. For the most used frames, a set of specific functions is provided. In case less known frames need to be manipulated, general purpose functions that interact with any frame id are also provided. More in the section about [extending functionality](extending_functionality).

#### Getter Functions

Retrieve information from a frame, they have the following name pattern:

* `ID3v2_Tag_get_[frame]_frame` where frame is the name of the desired frame to find. It can be one of the previously mentioned tags.

#### Setter Functions

Set new information in a frame, they have the following name pattern:

* `ID3v2_Tag_set_[frame]` where frame is the name of the desired frame to edit. It can be one of the previously mentioned tags.

#### Delete Functions

Delete frames from the tag, they have the following name pattern:

* `ID3v2_Tag_delete_[frame]` where frame is the name of the desired frame to delete. It can be one of the previously mentioned tags.

## Examples

For more examples, go to the [test](test) folder.

#### Load Tags

```C
ID3v2_Tag* tag = ID3v2_read_tag("file.mp3"); // Load the full tag from the file

// Alternatively, the buffer version can be used
// ID3v2_Tag* tag = ID3v2_read_tag_from_buffer(buffer, size);

if(tag == NULL)
{
  tag = ID3v2_Tag_new_empty();
}

// Read data from the tag
ID3v2_TextFrame* artist_frame = ID3v2_Tag_get_artist_frame(tag);
printf("artist: %s", artist_frame->data->text); // this only works if encoding = ISO

ID3v2_TextFrame* album_frame = ID3v2_Tag_get_album_frame(tag);
printf("album: %s", album_frame->data->text); // this only works if encoding = ISO
```

The `encoding` of the frame data tells how to read its text:

| Constant                  | Text                                                    |
| ------------------------- | ------------------------------------------------------- |
| `ID3v2_ENCODING_ISO`      | ISO-8859-1                                              |
| `ID3v2_ENCODING_UNICODE`  | UTF-16 with BOM                                         |
| `ID3v2_ENCODING_UTF16_BE` | Big endian UTF-16 without BOM, only in v2.4 text frames |
| `ID3v2_ENCODING_UTF8`     | UTF-8, only in v2.4                                     |

#### Edit Tags

```C
ID3v2_Tag* tag = ID3v2_read_tag("file.mp3"); // Load the full tag from the file

// Alternatively, the buffer version can be used
// ID3v2_Tag* tag = ID3v2_read_tag_from_buffer(buffer, size);

if(tag == NULL)
{
  tag = ID3v2_Tag_new_empty();
}

// Set the new info
ID3v2_Tag_set_title(tag, ID3v2_to_unicode("Title"));
ID3v2_Tag_set_artist(tag, ID3v2_to_unicode("Artist"));

// Write the updated tag to the file
ID3v2_write_tag("file.mp3", tag);
```

#### Delete Tags

```C
ID3v2_Tag* tag = ID3v2_read_tag("file.mp3"); // Load the full tag from the file

// Alternatively, the buffer version can be used
// ID3v2_Tag* tag = ID3v2_read_tag_from_buffer(buffer, size);

if(tag == NULL)
{
  tag = ID3v2_Tag_new_empty();
}

// We can delete single frames
ID3v2_Tag_delete_title(tag);
ID3v2_Tag_delete_artist(tag);

// Write the new tag to the file
ID3v2_write_tag("file.mp3", tag);

// Or we can delete the full tag
ID3v2_delete_tag("file.mp3");
```

## Extending Functionality

In case you need to read more esoteric frames than the ones provided by default, the library can be extended very easily to fit your needs.

#### Read New Frames

Suppose we want to read the frame that stores the copyright message (TCOP). We have to do the following:

```C
ID3v2_Tag* tag = ID3v2_read_tag("file.mp3"); // Load the full tag from the file

// Alternatively, the buffer version can be used
// ID3v2_Tag* tag = ID3v2_read_tag_from_buffer(buffer, size);

if(tag == NULL)
{
  tag = ID3v2_Tag_new_empty();
}

// That's it, the only extra bit necessary here is taking into account that TCOP is a
// text frame and we have to do the casting manually.
ID3v2_TextFrame* copyright_frame = (ID3v2_TextFrame*) ID3v2_Tag_get_frame(tag, "TCOP");
printf("copyright: %s", copyright_frame->data->text); // this only works if encoding = ISO
```

#### Edit New Frames

Suppose that now, we want to edit the copyright frame. We have to do the following:

```C
ID3v2_Tag* tag = ID3v2_read_tag("file.mp3"); // Load the full tag from the file

// Alternatively, the buffer version can be used
// ID3v2_Tag* tag = ID3v2_read_tag_from_buffer(buffer, size);

if(tag == NULL)
{
  tag = ID3v2_Tag_new_empty();
}

// Since TCOP is a text frame, we have to use the generic function that deals
// with text frames. There's another generic function to deal with comment frames
// and another one that deals with apic frames.
ID3v2_Tag_set_text_frame(tag, &(ID3v2_TextFrameInput) {
  .id = "TCOP",
  .flags = "\0\0",
  .text = "A copyright message"
});
```

#### Add Binary Frames

Any other frame can be added from its raw data, which is everything that goes after the frame header. For example, an event timing codes frame (ETCO):

```C
ID3v2_Tag* tag = ID3v2_read_tag("file.mp3"); // Load the full tag from the file

if(tag == NULL)
{
  tag = ID3v2_Tag_new_empty();
}

// Timestamps in milliseconds (0x02) and the start of the main part (0x03) at 1000 ms
const char events[] = { 0x02, 0x03, 0x00, 0x00, 0x03, (char) 0xE8 };

// This always adds a new frame, so we have to delete the existing one to replace it
ID3v2_Tag_delete_frame(tag, "ETCO");
ID3v2_Tag_add_binary_frame(tag, &(ID3v2_BinaryFrameInput) {
  .id = "ETCO",
  .flags = "\0\0",
  .size = sizeof(events),
  .data = events
});

// The data of these frames is returned as it is in the file
ID3v2_Frame* events_frame = ID3v2_Tag_get_frame(tag, "ETCO");
printf("size: %d", events_frame->header->size);

// Write the updated tag to the file
ID3v2_write_tag("file.mp3", tag);
```

## Compatibility Layer

In case you're not able to migrate your code to the new version of the library, a compatibility layer is provided that will make use of the new internals while presenting the old API. However, it's recommended that whenver possible, a full migration to the new API is done as the maintenance of this compatibility layer is not guarantee for future versions.

To use the compatibility layer simply include `id3v2lib.compat.h` instead of the regular one. This will allow you to keep using the old functions but using the revamped code internally.

```C
#include <stdio.h>
#include <id3v2lib.compat.h>

int main()
{
    ID3v2_tag* tag = load_tag("file.mp3");
    if (tag == NULL) tag = new_tag();

    ID3v2_frame* album_frame = tag_get_album(tag);
    ID3v2_frame_text_content* album_content = parse_text_frame_content(album_frame);
    printf("Album: %s", album_content->data);
}
```

## Projects

Is your project is using this library? Let me know it and I'll add it here!

## Copyright

Copyright (c) 2013 Lars Ruiz. See [LICENSE](LICENSE) for details.

## Questions?

If you have any questions or suggestions, please feel free to ask or raise an issue.
