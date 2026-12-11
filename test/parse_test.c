/*
 * This file is part of id3v2lib library
 *
 * Copyright (c) Lars Ruiz
 *
 * For the full copyright and license information, please view the LICENSE
 * file that was distributed with this source code.
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "assertion_utils.h"
#include "id3v2lib.h"
#include "test_utils.h"

#include "parse_test.h"

#define ORIGINAL_FILE "extra/no_tag.mp3"
#define EDITED_FILE "extra/file_edited.mp3"
#define PADDING_LENGTH 50
#define EXTENDED_HEADER_FLAG 0x40

// Includes the null character that C adds to the literal
#define TITLE_FRAME "TIT2\x00\x00\x00\x07\x00\x00\x00Title"

/**
 * Parses a tag with the provided frames, which have to be a string literal. The buffer has the
 * exact size of the tag so AddressSanitizer can detect any read past its end.
 */
#define PARSE_TAG(frames, padding) parse_tag(3, 0, frames, sizeof(frames), padding)

static ID3v2_Tag* parse_tag(
    const char major_version,
    const char flags,
    const char* frames,
    const int frames_size,
    const int padding
)
{
    const int tag_size = frames_size + padding;
    char* buffer = (char*) calloc(ID3v2_TAG_HEADER_LENGTH + tag_size, sizeof(char));

    memcpy(buffer, "ID3", ID3v2_TAG_HEADER_IDENTIFIER_LENGTH);
    buffer[3] = major_version;
    buffer[5] = flags;
    buffer[8] = tag_size >> 7;
    buffer[9] = tag_size & 0x7F;
    memcpy(buffer + ID3v2_TAG_HEADER_LENGTH, frames, frames_size);

    ID3v2_Tag* tag = ID3v2_read_tag_from_buffer(buffer, ID3v2_TAG_HEADER_LENGTH + tag_size);
    free(buffer);

    return tag;
}

/**
 * Writes the tag to a file and reads it back. Frees the original one.
 */
static ID3v2_Tag* rewrite_tag(ID3v2_Tag* tag)
{
    clone_file(ORIGINAL_FILE, EDITED_FILE);
    ID3v2_write_tag(EDITED_FILE, tag);
    ID3v2_Tag_free(tag);

    ID3v2_Tag* edited_tag = ID3v2_read_tag(EDITED_FILE);
    assert(edited_tag != NULL);
    remove(EDITED_FILE);

    return edited_tag;
}

static void assert_title(ID3v2_Tag* tag, const char* title)
{
    assert(ID3v2_Tag_get_title_frame(tag) != NULL);
    assert_text_frame(
        ID3v2_Tag_get_title_frame(tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_TITLE_FRAME_ID,
            .flags = "\0\0",
            .text = title,
        }
    );
}

static void unterminated_text_test()
{
    // ISO
    ID3v2_Tag* tag = PARSE_TAG("TIT2\x00\x00\x00\x06\x00\x00\x00Title" TITLE_FRAME, PADDING_LENGTH);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // UTF-16
    tag = PARSE_TAG("TIT2\x00\x00\x00\x07\x00\x00\x01\xFF\xFE" "A\x00" "B\x00", PADDING_LENGTH);
    assert_title(tag, "\xFF\xFE" "A\x00" "B\x00\x00");
    ID3v2_Tag_free(tag);

    // UTF-16 with half a character at the end
    tag = PARSE_TAG("TIT2\x00\x00\x00\x06\x00\x00\x01\xFF\xFE" "A\x00" "B", PADDING_LENGTH);
    assert_title(tag, "\xFF\xFE" "A\x00" "B\x00\x00");
    ID3v2_Tag_free(tag);

    printf("PARSE TEST UNTERMINATED TEXT: OK\n");
}

static void unterminated_comment_test()
{
    ID3v2_Tag* tag =
        PARSE_TAG("COMM\x00\x00\x00\x0A\x00\x00\x00" "eng\x00" "Hello" TITLE_FRAME, PADDING_LENGTH);
    assert_comment_frame(
        ID3v2_Tag_get_comment_frame(tag),
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = "",
            .comment = "Hello",
        }
    );
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // Only a description, and not even that one is terminated
    tag = PARSE_TAG("COMM\x00\x00\x00\x09\x00\x00\x00" "engHello" TITLE_FRAME, PADDING_LENGTH);
    assert_comment_frame(
        ID3v2_Tag_get_comment_frame(tag),
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = "Hello",
            .comment = "",
        }
    );
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    printf("PARSE TEST UNTERMINATED COMMENT: OK\n");
}

static void malformed_frames_test()
{
    // Empty frame
    ID3v2_Tag* tag =
        PARSE_TAG("TALB\x00\x00\x00\x00\x00\x00" TITLE_FRAME, PADDING_LENGTH);
    assert(ID3v2_Tag_get_album_frame(tag) == NULL);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // Comment without space for the language
    tag = PARSE_TAG("COMM\x00\x00\x00\x03\x00\x00\x00" "en" TITLE_FRAME, PADDING_LENGTH);
    assert(ID3v2_Tag_get_comment_frame(tag) == NULL);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // Picture that ends in the middle of the mime type
    tag = PARSE_TAG("APIC\x00\x00\x00\x05\x00\x00\x00" "imag" TITLE_FRAME, PADDING_LENGTH);
    assert(ID3v2_Tag_get_album_cover_frame(tag) == NULL);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // Picture that ends in the middle of the description
    tag = PARSE_TAG(
        "APIC\x00\x00\x00\x0D\x00\x00\x00" "image/png\x00\x03" "D" TITLE_FRAME,
        PADDING_LENGTH
    );
    assert(ID3v2_Tag_get_album_cover_frame(tag) == NULL);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // Frames bigger than the tag, there's no way to know where the next one starts
    tag = PARSE_TAG(TITLE_FRAME "\x00" "TALB\x7F\xFF\xFF\xFF\x00\x00\x00" "Album", 0);
    assert_title(tag, "Title");
    assert(ID3v2_Tag_get_album_frame(tag) == NULL);
    ID3v2_Tag_free(tag);

    tag = PARSE_TAG(TITLE_FRAME "\x00" "TALB\xFF\xFF\xFF\xFF\x00\x00\x00" "Album", 0);
    assert_title(tag, "Title");
    assert(ID3v2_Tag_get_album_frame(tag) == NULL);
    ID3v2_Tag_free(tag);

    printf("PARSE TEST MALFORMED FRAMES: OK\n");
}

static void truncated_tag_test()
{
    // Buffers that end before the tag header does
    char* buffer = (char*) malloc(2 * sizeof(char));
    memcpy(buffer, "ID", 2);
    assert(ID3v2_read_tag_from_buffer(buffer, 2) == NULL);
    free(buffer);

    buffer = (char*) malloc(9 * sizeof(char));
    memcpy(buffer, "ID3\x03\x00\x00\x00\x00\x00", 9);
    assert(ID3v2_read_tag_from_buffer(buffer, 9) == NULL);
    free(buffer);

    // A file that ends right after a header that announces a big tag
    FILE* fp = fopen(EDITED_FILE, "wb");
    fwrite("ID3\x03\x00\x00\x00\x04\x00\x00", sizeof(char), ID3v2_TAG_HEADER_LENGTH, fp);
    fclose(fp);

    ID3v2_Tag* tag = ID3v2_read_tag(EDITED_FILE);
    assert(tag != NULL);
    assert(tag->header->tag_size == 0);
    assert(tag->frames->frame == NULL);
    ID3v2_Tag_free(tag);
    remove(EDITED_FILE);

    // The same, but it ends in the middle of the second frame
    fp = fopen(EDITED_FILE, "wb");
    const char truncated_tag[] =
        "ID3\x03\x00\x00\x00\x04\x00\x00" TITLE_FRAME "\x00" "TALB\x00\x00";
    fwrite(truncated_tag, sizeof(char), sizeof(truncated_tag) - 1, fp);
    fclose(fp);

    tag = ID3v2_read_tag(EDITED_FILE);
    assert_title(tag, "Title");
    assert(ID3v2_Tag_get_album_frame(tag) == NULL);
    assert(tag->header->tag_size == 23);
    ID3v2_Tag_free(tag);
    remove(EDITED_FILE);

    printf("PARSE TEST TRUNCATED TAG: OK\n");
}

static void tag_size_test()
{
    // Terminating the strings makes the frames bigger than the original tag
    ID3v2_Tag* tag = PARSE_TAG(
        "TALB\x00\x00\x00\x06\x00\x00\x00" "Album"
        "TPE1\x00\x00\x00\x07\x00\x00\x00" "Artist"
        "TIT2\x00\x00\x00\x07\x00\x00\x00" "Title",
        0
    );
    assert(tag->header->tag_size == 17 + 18 + 17);
    assert(tag->padding_size == 0);
    ID3v2_Tag_free(tag);

    // If there is padding, they use it
    tag = PARSE_TAG("TALB\x00\x00\x00\x06\x00\x00\x00" "Album" TITLE_FRAME, PADDING_LENGTH);
    assert(tag->header->tag_size == 16 + 17 + PADDING_LENGTH);
    assert(tag->padding_size == PADDING_LENGTH - 1);
    ID3v2_Tag_free(tag);

    printf("PARSE TEST TAG SIZE: OK\n");
}

static void assert_text_data(
    ID3v2_Tag* tag,
    const char* frame_id,
    const char encoding,
    const char* text,
    const int size
)
{
    ID3v2_TextFrame* frame = (ID3v2_TextFrame*) ID3v2_Tag_get_frame(tag, frame_id);
    assert(frame != NULL);
    assert(frame->header->size == size + ID3v2_FRAME_ENCODING_LENGTH);
    assert(frame->data->encoding == encoding);
    assert(frame->data->size == size);
    assert(memcmp(frame->data->text, text, size) == 0);
}

static void multiple_strings_test()
{
    // Description and value
    ID3v2_Tag* tag =
        PARSE_TAG("TXXX\x00\x00\x00\x0B\x00\x00\x00" "desc\x00value" TITLE_FRAME, PADDING_LENGTH);
    assert_text_data(tag, "TXXX", ID3v2_ENCODING_ISO, "desc\x00value", 11);
    assert_title(tag, "Title");

    tag = rewrite_tag(tag);
    assert_text_data(tag, "TXXX", ID3v2_ENCODING_ISO, "desc\x00value", 11);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // UTF-16 with an empty description that doesn't have a BOM
    tag = PARSE_TAG(
        "TXXX\x00\x00\x00\x07\x00\x00\x01\x00\x00\xFF\xFE" "A\x00" TITLE_FRAME,
        PADDING_LENGTH
    );
    tag = rewrite_tag(tag);
    assert_text_data(tag, "TXXX", ID3v2_ENCODING_UNICODE, "\x00\x00\xFF\xFE" "A\x00\x00", 8);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // Several values
    tag = PARSE_TAG("TPE1\x00\x00\x00\x08\x00\x00\x00" "One\x00Two" TITLE_FRAME, PADDING_LENGTH);
    tag = rewrite_tag(tag);
    assert_text_data(tag, "TPE1", ID3v2_ENCODING_ISO, "One\x00Two", 8);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // Null characters at the end aren't more strings
    tag = PARSE_TAG("TIT2\x00\x00\x00\x09\x00\x00\x00" "Title\x00\x00", PADDING_LENGTH);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    printf("PARSE TEST MULTIPLE STRINGS: OK\n");
}

static void many_frames_test()
{
    const char frame[] = "XXXX\x00\x00\x00\x01\x00\x00" "A";
    const int frame_size = sizeof(frame) - 1;
    const int frame_count = 100000;
    const int tag_size = frame_count * frame_size;
    char* buffer = (char*) calloc(ID3v2_TAG_HEADER_LENGTH + tag_size, sizeof(char));

    memcpy(buffer, "ID3\x03", 4);
    buffer[6] = (tag_size >> 21) & 0x7F;
    buffer[7] = (tag_size >> 14) & 0x7F;
    buffer[8] = (tag_size >> 7) & 0x7F;
    buffer[9] = tag_size & 0x7F;

    for (int i = 0; i < frame_count; i++)
    {
        memcpy(buffer + ID3v2_TAG_HEADER_LENGTH + i * frame_size, frame, frame_size);
    }

    // The last one is a title, to check that every frame is reachable in the right order
    memcpy(buffer + ID3v2_TAG_HEADER_LENGTH + tag_size - frame_size, "TIT2", 4);

    const clock_t start = clock();
    ID3v2_Tag* tag = ID3v2_read_tag_from_buffer(buffer, ID3v2_TAG_HEADER_LENGTH + tag_size);
    const double seconds = (double) (clock() - start) / CLOCKS_PER_SEC;
    free(buffer);

    // It took minutes when adding a frame walked the whole list
    assert(seconds < 5);

    int count = 0;
    ID3v2_FrameList* last = tag->frames;

    while (last->next != NULL)
    {
        count++;
        last = last->next;
    }

    assert(count == frame_count - 1);
    assert(last->start == tag->frames);
    assert(last->frame == (ID3v2_Frame*) ID3v2_Tag_get_title_frame(tag));
    ID3v2_Tag_free(tag);

    printf("PARSE TEST MANY FRAMES: OK\n");
}

static void unknown_frames_test()
{
    // Their ids start like the ones of comments and pictures, but they're different frames
    ID3v2_Tag* tag = PARSE_TAG(
        "CHAP\x00\x00\x00\x0B\x00\x00" "ch1\x00" "1234567"
        "AENC\x00\x00\x00\x05\x00\x00" "a\x00" "123" TITLE_FRAME,
        PADDING_LENGTH
    );
    tag = rewrite_tag(tag);

    ID3v2_Frame* chapter = ID3v2_Tag_get_frame(tag, "CHAP");
    assert(chapter != NULL);
    assert(chapter->header->size == 11);
    assert(memcmp(chapter->data, "ch1\x00" "1234567", 11) == 0);

    ID3v2_Frame* encryption = ID3v2_Tag_get_frame(tag, "AENC");
    assert(encryption != NULL);
    assert(encryption->header->size == 5);
    assert(memcmp(encryption->data, "a\x00" "123", 5) == 0);

    assert(ID3v2_Tag_get_comment_frame(tag) == NULL);
    assert(ID3v2_Tag_get_album_cover_frame(tag) == NULL);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    printf("PARSE TEST UNKNOWN FRAMES: OK\n");
}

static void extended_header_test()
{
    // In v2.3 the size doesn't include its own 4 bytes
    const char v23_tag[] = "\x00\x00\x00\x06\x00\x00\x00\x00\x00\x00" TITLE_FRAME;
    ID3v2_Tag* tag =
        parse_tag(3, EXTENDED_HEADER_FLAG, v23_tag, sizeof(v23_tag), PADDING_LENGTH);
    assert_title(tag, "Title");

    // The extended header isn't written back, so the flag can't be there either
    tag = rewrite_tag(tag);
    assert((tag->header->flags & EXTENDED_HEADER_FLAG) == 0);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // In v2.4 it does
    const char v24_tag[] = "\x00\x00\x00\x06\x01\x00" TITLE_FRAME;
    tag = parse_tag(4, EXTENDED_HEADER_FLAG, v24_tag, sizeof(v24_tag), PADDING_LENGTH);
    assert_title(tag, "Title");
    tag = rewrite_tag(tag);
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    printf("PARSE TEST EXTENDED HEADER: OK\n");
}

static void text_encoding_test()
{
    // UTF-8
    const char utf8_frames[] =
        "TPE1\x00\x00\x00\x07\x00\x00\x03" "Ni\xC3\xB1o\x00"
        "COMM\x00\x00\x00\x0F\x00\x00\x03" "eng" "A\xC3\xB1o\x00" "Se\xC3\xB1" "al"
        "APIC\x00\x00\x00\x15\x00\x00\x03" "image/png\x00\x03" "A\xC3\xB1o\x00" "data"
        TITLE_FRAME;
    ID3v2_Tag* tag = parse_tag(4, 0, utf8_frames, sizeof(utf8_frames), PADDING_LENGTH);

    // The second time, with what was written to the file
    for (int i = 0; i < 2; i++)
    {
        assert_text_data(tag, "TPE1", ID3v2_ENCODING_UTF8, "Ni\xC3\xB1o", 6);

        ID3v2_CommentFrame* comment = ID3v2_Tag_get_comment_frame(tag);
        assert(comment->data->encoding == ID3v2_ENCODING_UTF8);
        assert(strcmp(comment->data->short_description, "A\xC3\xB1o") == 0);
        assert(strcmp(comment->data->comment, "Se\xC3\xB1" "al") == 0);

        ID3v2_ApicFrame* picture = ID3v2_Tag_get_album_cover_frame(tag);
        assert(picture->data->encoding == ID3v2_ENCODING_UTF8);
        assert(strcmp(picture->data->description, "A\xC3\xB1o") == 0);
        assert(picture->data->picture_size == 4);
        assert(memcmp(picture->data->data, "data", 4) == 0);

        assert_title(tag, "Title");
        tag = rewrite_tag(tag);
    }

    ID3v2_Tag_free(tag);

    // UTF-16 without BOM
    const char utf16_be_frames[] =
        "TPE1\x00\x00\x00\x05\x00\x00\x02\x00N\x00i"
        "COMM\x00\x00\x00\x0C\x00\x00\x02" "eng\x00" "D\x00\x00\x00H\x00i"
        "APIC\x00\x00\x00\x14\x00\x00\x02" "image/png\x00\x03\x00" "D\x00\x00" "data"
        TITLE_FRAME;
    tag = parse_tag(4, 0, utf16_be_frames, sizeof(utf16_be_frames), PADDING_LENGTH);
    tag = rewrite_tag(tag);
    assert_text_data(tag, "TPE1", ID3v2_ENCODING_UTF16_BE, "\x00N\x00i\x00", 6);
    // Comments and descriptions get a BOM
    assert_comment_frame(
        ID3v2_Tag_get_comment_frame(tag),
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = "\xFE\xFF\x00" "D\x00",
            .comment = "\xFE\xFF\x00H\x00i\x00",
        }
    );
    assert_apic_frame(
        ID3v2_Tag_get_album_cover_frame(tag),
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = "\xFE\xFF\x00" "D\x00",
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = "data",
            .picture_size = 4,
        }
    );
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // Empty UTF-16 descriptions without BOM
    tag = PARSE_TAG(
        "COMM\x00\x00\x00\x0C\x00\x00\x01" "eng\x00\x00\xFF\xFE" "H\x00i\x00"
        "APIC\x00\x00\x00\x12\x00\x00\x01" "image/png\x00\x03\x00\x00" "data"
        TITLE_FRAME,
        PADDING_LENGTH
    );
    tag = rewrite_tag(tag);
    assert_comment_frame(
        ID3v2_Tag_get_comment_frame(tag),
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = EMPTY_UNICODE_STR,
            .comment = "\xFF\xFE" "H\x00i\x00\x00",
        }
    );
    assert_apic_frame(
        ID3v2_Tag_get_album_cover_frame(tag),
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = EMPTY_UNICODE_STR,
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = "data",
            .picture_size = 4,
        }
    );
    assert_title(tag, "Title");
    ID3v2_Tag_free(tag);

    // An ISO description with a UTF-16 comment, like the ones this library can write
    tag = ID3v2_Tag_new_empty();
    ID3v2_CommentFrameInput mixed_comment = {
        .flags = "\0\0",
        .language = "eng",
        .short_description = "Desc",
        .comment = "\xFF\xFE" "H\x00i\x00\x00",
    };
    ID3v2_Tag_add_comment_frame(tag, &mixed_comment);
    tag = rewrite_tag(tag);
    assert_comment_frame(ID3v2_Tag_get_comment_frame(tag), &mixed_comment);
    ID3v2_Tag_free(tag);

    printf("PARSE TEST TEXT ENCODING: OK\n");
}

void parse_test_main()
{
    unterminated_text_test();
    unterminated_comment_test();
    malformed_frames_test();
    truncated_tag_test();
    tag_size_test();
    multiple_strings_test();
    many_frames_test();
    unknown_frames_test();
    extended_header_test();
    text_encoding_test();
}
