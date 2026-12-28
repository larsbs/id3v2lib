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

#include "assertion_utils.h"
#include "id3v2lib.h"
#include "test_utils.h"

#include "set_test.h"

#define ORIGINAL_FILE "extra/file.mp3"
#define EDITED_FILE "extra/file_edited.mp3"
#define NO_TAG_FILE "extra/no_tag.mp3"

static int get_frames_size(ID3v2_Tag* tag)
{
    int size = 0;

    for (ID3v2_FrameList* list = tag->frames; list != NULL; list = list->next)
    {
        size += list->frame->header->size + ID3v2_FRAME_HEADER_LENGTH;
    }

    return size;
}

static void unicode_utils_test()
{
    // A string that can't be modified is a valid input
    const char* text = "Text";
    char* unicode_text = ID3v2_to_unicode(text);
    assert(memcmp(unicode_text, "\xFF\xFE" "T\x00" "e\x00" "x\x00" "t\x00\x00", 12) == 0);
    free(unicode_text);

    // With a BOM there's nothing to convert, so it's the same string
    const char* empty_text = ID3v2_EMPTY_UNICODE_STR;
    assert(ID3v2_to_unicode(empty_text) == empty_text);

    // The old name is still there
    assert(memcmp(EMPTY_UNICODE_STR, ID3v2_EMPTY_UNICODE_STR, 4) == 0);

    printf("SET TEST UNICODE UTILS: OK\n");
}

void edit_test()
{
    // Clone the file to not having to modify the original
    clone_file(ORIGINAL_FILE, EDITED_FILE);

    ID3v2_Tag* tag = ID3v2_read_tag(EDITED_FILE);

    if (tag == NULL)
    {
        tag = ID3v2_Tag_new_empty();
    }

    char* artist = ID3v2_to_unicode("Artist");
    ID3v2_Tag_set_artist(tag, artist);

    char* album = ID3v2_to_unicode("Album");
    ID3v2_Tag_set_album(tag, album);

    char* title = ID3v2_to_unicode("Title");
    ID3v2_Tag_set_title(tag, title);

    ID3v2_Tag_set_track(tag, "00");

    char* album_artist = ID3v2_to_unicode("Album Artist");
    ID3v2_Tag_set_album_artist(tag, album_artist);

    char* genre = ID3v2_to_unicode("Genre");
    ID3v2_Tag_set_genre(tag, genre);

    ID3v2_Tag_set_year(tag, "0000");

    ID3v2_Tag_set_disc_number(tag, "00");

    char* composer = ID3v2_to_unicode("Writter");
    ID3v2_Tag_set_composer(tag, composer);

    char* comment = ID3v2_to_unicode("Comment");
    char* short_desc = ID3v2_to_unicode("Short Description");
    ID3v2_Tag_set_comment(tag, "eng", comment);
    ID3v2_Tag_add_comment_frame(
        tag,
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = short_desc,
            .comment = comment,
        }
    );

    FILE* album_cover_fp = fopen("extra/album_cover.png", "rb");
    fseek(album_cover_fp, 0L, SEEK_END);
    const int cover_file_size = ftell(album_cover_fp);
    fseek(album_cover_fp, 0L, SEEK_SET);
    char* picture_data = (char*) malloc(cover_file_size * sizeof(char));
    fread(picture_data, 1, cover_file_size, album_cover_fp);
    char* description = ID3v2_to_unicode("Description");
    fclose(album_cover_fp);

    ID3v2_Tag_set_album_cover(tag, ID3v2_MIME_TYPE_PNG, cover_file_size, picture_data);
    ID3v2_Tag_add_apic_frame(
        tag,
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = description,
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = picture_data,
            .picture_size = cover_file_size,
        }
    );

    // Write the edited tag
    ID3v2_write_tag(EDITED_FILE, tag);

    // Verify the written data
    ID3v2_Tag* edited_tag = ID3v2_read_tag(EDITED_FILE);
    assert(edited_tag != NULL);

    assert_text_frame(
        ID3v2_Tag_get_artist_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_ARTIST_FRAME_ID,
            .flags = "\0\0",
            .text = artist,
        }
    );
    free(artist);

    assert_text_frame(
        ID3v2_Tag_get_album_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_ALBUM_FRAME_ID,
            .flags = "\0\0",
            .text = album,
        }
    );
    free(album);

    assert_text_frame(
        ID3v2_Tag_get_title_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_TITLE_FRAME_ID,
            .flags = "\0\0",
            .text = title,
        }
    );
    free(title);

    assert_text_frame(
        ID3v2_Tag_get_track_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_TRACK_FRAME_ID,
            .flags = "\0\0",
            .text = "00",
        }
    );

    assert_text_frame(
        ID3v2_Tag_get_album_artist_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_ALBUM_ARTIST_FRAME_ID,
            .flags = "\0\0",
            .text = album_artist,
        }
    );
    free(album_artist);

    assert_text_frame(
        ID3v2_Tag_get_genre_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_GENRE_FRAME_ID,
            .flags = "\0\0",
            .text = genre,
        }
    );
    free(genre);

    assert_text_frame(
        ID3v2_Tag_get_year_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_YEAR_FRAME_ID,
            .flags = "\0\0",
            .text = "0000",
        }
    );

    assert_text_frame(
        ID3v2_Tag_get_disc_number_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_DISC_NUMBER_FRAME_ID,
            .flags = "\0\0",
            .text = "00",
        }
    );

    assert_text_frame(
        ID3v2_Tag_get_composer_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_COMPOSER_FRAME_ID,
            .flags = "\0\0",
            .text = composer,
        }
    );
    free(composer);

    assert_comment_frame(
        ID3v2_Tag_get_comment_frame(edited_tag),
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = EMPTY_UNICODE_STR,
            .comment = comment,
        }
    );

    ID3v2_FrameList* comments = ID3v2_Tag_get_comment_frames(edited_tag);
    assert_comment_frame(
        (ID3v2_CommentFrame*) comments->next->frame,
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = short_desc,
            .comment = comment,
        }
    );
    ID3v2_FrameList_unlink(comments);
    free(comment);
    free(short_desc);

    assert_apic_frame(
        ID3v2_Tag_get_album_cover_frame(edited_tag),
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = EMPTY_UNICODE_STR,
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = picture_data,
            .picture_size = cover_file_size,
        }
    );

    ID3v2_FrameList* apics = ID3v2_Tag_get_apic_frames(edited_tag);
    assert_apic_frame(
        (ID3v2_ApicFrame*) apics->next->frame,
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = description,
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = picture_data,
            .picture_size = cover_file_size,
        }
    );
    ID3v2_FrameList_unlink(apics);
    free(picture_data);
    free(description);

    // Clean up
    remove(EDITED_FILE);

    ID3v2_Tag_free(tag);
    ID3v2_Tag_free(edited_tag);

    printf("SET TEST: OK\n");
}

void new_tag_test()
{
    clone_file(NO_TAG_FILE, EDITED_FILE);

    ID3v2_Tag* tag = ID3v2_Tag_new_empty();

    ID3v2_Tag_set_artist(tag, "Artist");
    ID3v2_Tag_set_comment(tag, "eng", "Comment");
    ID3v2_Tag_add_comment_frame(
        tag,
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = "Description",
            .comment = "Second comment",
        }
    );
    ID3v2_Tag_set_album_cover(tag, ID3v2_MIME_TYPE_PNG, 4, "data");
    ID3v2_Tag_add_apic_frame(
        tag,
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = "Description",
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = "data",
            .picture_size = 4,
        }
    );
    ID3v2_Tag_set_title(tag, "Title");
    assert(tag->header->tag_size == get_frames_size(tag));

    ID3v2_Tag_set_artist(tag, "Longer Artist");
    ID3v2_Tag_delete_comment_frame(tag, 0);
    ID3v2_Tag_delete_apic_frame(tag, 0);
    assert(tag->header->tag_size == get_frames_size(tag));

    ID3v2_write_tag(EDITED_FILE, tag);

    ID3v2_Tag* edited_tag = ID3v2_read_tag(EDITED_FILE);
    assert(edited_tag != NULL);

    assert_text_frame(
        ID3v2_Tag_get_artist_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_ARTIST_FRAME_ID,
            .flags = "\0\0",
            .text = "Longer Artist",
        }
    );
    assert_comment_frame(
        ID3v2_Tag_get_comment_frame(edited_tag),
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = "Description",
            .comment = "Second comment",
        }
    );
    assert_apic_frame(
        ID3v2_Tag_get_album_cover_frame(edited_tag),
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = "Description",
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = "data",
            .picture_size = 4,
        }
    );
    assert_text_frame(
        ID3v2_Tag_get_title_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_TITLE_FRAME_ID,
            .flags = "\0\0",
            .text = "Title",
        }
    );

    // Deleting the tag should leave the audio as it was
    ID3v2_delete_tag(EDITED_FILE);
    assert_same_file(NO_TAG_FILE, EDITED_FILE);

    // Clean up
    remove(EDITED_FILE);

    ID3v2_Tag_free(tag);
    ID3v2_Tag_free(edited_tag);

    printf("SET TEST NEW TAG: OK\n");
}

static void text_frame_id_test()
{
    ID3v2_Tag* tag = ID3v2_Tag_new_empty();

    // These ids belong to other types of frames
    ID3v2_Tag_set_text_frame(
        tag,
        &(ID3v2_TextFrameInput){
            .id = ID3v2_COMMENT_FRAME_ID,
            .flags = "\0\0",
            .text = "Text",
        }
    );
    ID3v2_Tag_set_text_frame(
        tag,
        &(ID3v2_TextFrameInput){
            .id = ID3v2_ALBUM_COVER_FRAME_ID,
            .flags = "\0\0",
            .text = "Text",
        }
    );
    assert(tag->frames->frame == NULL);
    assert(tag->header->tag_size == 0);

    ID3v2_Tag_set_text_frame(
        tag,
        &(ID3v2_TextFrameInput){
            .id = "TCOP",
            .flags = "\0\0",
            .text = "Text",
        }
    );
    assert(ID3v2_Tag_get_frame(tag, "TCOP") != NULL);

    ID3v2_Tag_free(tag);

    printf("SET TEST TEXT FRAME ID: OK\n");
}

void v24_tag_test()
{
    clone_file(NO_TAG_FILE, EDITED_FILE);

    // Sizes over 127 are the ones that change when they're encoded as syncsafe integers
    char text[301];
    memset(text, 'a', 300);
    text[300] = '\0';

    ID3v2_Tag* tag = ID3v2_Tag_new_empty();
    tag->header->major_version = 4;

    ID3v2_Tag_set_artist(tag, text);
    ID3v2_Tag_set_comment(tag, "eng", text);
    ID3v2_Tag_set_album_cover(tag, ID3v2_MIME_TYPE_PNG, 300, text);
    ID3v2_Tag_set_title(tag, "Title");
    ID3v2_write_tag(EDITED_FILE, tag);

    ID3v2_Tag* edited_tag = ID3v2_read_tag(EDITED_FILE);
    assert(edited_tag != NULL);
    assert(edited_tag->header->major_version == 4);

    assert_text_frame(
        ID3v2_Tag_get_artist_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_ARTIST_FRAME_ID,
            .flags = "\0\0",
            .text = text,
        }
    );
    assert_comment_frame(
        ID3v2_Tag_get_comment_frame(edited_tag),
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            // An ISO comment gets an ISO description, other programs can't read them mixed
            .short_description = "",
            .comment = text,
        }
    );
    assert_apic_frame(
        ID3v2_Tag_get_album_cover_frame(edited_tag),
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = EMPTY_UNICODE_STR,
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = text,
            .picture_size = 300,
        }
    );
    assert_text_frame(
        ID3v2_Tag_get_title_frame(edited_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_TITLE_FRAME_ID,
            .flags = "\0\0",
            .text = "Title",
        }
    );

    // Clean up
    remove(EDITED_FILE);

    ID3v2_Tag_free(tag);
    ID3v2_Tag_free(edited_tag);

    printf("SET TEST V2.4: OK\n");
}

static void assert_binary_frame(ID3v2_Frame* frame, const char* data, const int size)
{
    assert(frame != NULL);
    assert(frame->header->size == size);
    assert(memcmp(frame->data, data, size) == 0);
}

static void add_binary_frame(ID3v2_Tag* tag, const char* id, const char* data, const int size)
{
    ID3v2_Tag_add_binary_frame(
        tag,
        &(ID3v2_BinaryFrameInput){
            .id = id,
            .flags = "\0\0",
            .size = size,
            .data = data,
        }
    );
}

static void binary_frame_test(const char* file, const int major_version)
{
    clone_file(file, EDITED_FILE);

    ID3v2_Tag* tag = ID3v2_read_tag(EDITED_FILE);

    if (tag == NULL)
    {
        tag = ID3v2_Tag_new_empty();
        tag->header->major_version = major_version;
    }

    const char events[] = "\x02\x03\x00\x00\x03\xE8";
    const int events_size = 6;
    char private_data[300];
    memset(private_data, 0xFF, 300);

    add_binary_frame(tag, "ETCO", events, events_size);
    add_binary_frame(tag, "PRIV", "owner\0first", 11);
    add_binary_frame(tag, "PRIV", private_data, 300);

    // Frames with their own type
    add_binary_frame(tag, "TCOP", "\0Copyright", 10);

    // Empty and malformed frames
    const int tag_size = tag->header->tag_size;
    add_binary_frame(tag, "GEOB", "", 0);
    add_binary_frame(tag, "GEOB", "", -1);
    add_binary_frame(tag, "COMM", "\0en", 3);
    assert(tag->header->tag_size == tag_size);

    ID3v2_write_tag(EDITED_FILE, tag);

    ID3v2_Tag* edited_tag = ID3v2_read_tag(EDITED_FILE);
    assert(edited_tag != NULL);
    assert_binary_frame(ID3v2_Tag_get_frame(edited_tag, "ETCO"), events, events_size);

    ID3v2_FrameList* private_frames = ID3v2_Tag_get_frames(edited_tag, "PRIV");
    assert_binary_frame(private_frames->frame, "owner\0first", 11);
    assert_binary_frame(private_frames->next->frame, private_data, 300);
    ID3v2_FrameList_unlink(private_frames);

    assert_text_frame(
        (ID3v2_TextFrame*) ID3v2_Tag_get_frame(edited_tag, "TCOP"),
        &(ID3v2_TextFrameInput){
            .id = "TCOP",
            .flags = "\0\0",
            .text = "Copyright",
        }
    );
    assert(ID3v2_Tag_get_frame(edited_tag, "GEOB") == NULL);

    // Clean up
    remove(EDITED_FILE);

    ID3v2_Tag_free(tag);
    ID3v2_Tag_free(edited_tag);

    printf("SET TEST BINARY FRAME: OK\n");
}

static void write_to_buffer_test(const int major_version)
{
    int size = -1;
    ID3v2_Tag* tag = ID3v2_Tag_new_empty();
    tag->header->major_version = major_version;

    // Empty tag
    char* buffer = ID3v2_write_tag_to_buffer(tag, &size);
    assert(buffer != NULL);
    assert(size == ID3v2_TAG_HEADER_LENGTH);
    assert(memcmp(buffer, "ID3", ID3v2_TAG_HEADER_IDENTIFIER_LENGTH) == 0);
    free(buffer);

    // Sizes over 127 are the ones that change when they're encoded as syncsafe integers
    char private_data[300];
    memset(private_data, 0xFF, 300);

    ID3v2_Tag_set_title(tag, "Title");
    ID3v2_Tag_set_artist(tag, "\xFF\xFE" "A\x00" "B\x00\x00");
    ID3v2_Tag_set_comment(tag, "eng", "Comment");
    ID3v2_Tag_set_album_cover(tag, ID3v2_MIME_TYPE_PNG, 300, private_data);
    add_binary_frame(tag, "PRIV", private_data, 300);

    buffer = ID3v2_write_tag_to_buffer(tag, &size);
    assert(buffer != NULL);
    assert(size == ID3v2_TAG_HEADER_LENGTH + get_frames_size(tag));

    ID3v2_Tag* read_tag = ID3v2_read_tag_from_buffer(buffer, size);
    assert(read_tag != NULL);
    assert(read_tag->header->major_version == major_version);
    assert(read_tag->header->tag_size == size - ID3v2_TAG_HEADER_LENGTH);
    assert_text_frame(
        ID3v2_Tag_get_title_frame(read_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_TITLE_FRAME_ID,
            .flags = "\0\0",
            .text = "Title",
        }
    );
    assert_text_frame(
        ID3v2_Tag_get_artist_frame(read_tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_ARTIST_FRAME_ID,
            .flags = "\0\0",
            .text = "\xFF\xFE" "A\x00" "B\x00\x00",
        }
    );
    assert_comment_frame(
        ID3v2_Tag_get_comment_frame(read_tag),
        &(ID3v2_CommentFrameInput){
            .flags = "\0\0",
            .language = "eng",
            .short_description = "",
            .comment = "Comment",
        }
    );
    assert_apic_frame(
        ID3v2_Tag_get_album_cover_frame(read_tag),
        &(ID3v2_ApicFrameInput){
            .flags = "\0\0",
            .mime_type = ID3v2_MIME_TYPE_PNG,
            .description = ID3v2_EMPTY_UNICODE_STR,
            .picture_type = ID3v2_PIC_TYPE_FRONT_COVER,
            .data = private_data,
            .picture_size = 300,
        }
    );
    assert_binary_frame(ID3v2_Tag_get_frame(read_tag, "PRIV"), private_data, 300);
    ID3v2_Tag_free(read_tag);
    free(buffer);

    // The file has the same bytes, plus the padding that is added to it
    clone_file(NO_TAG_FILE, EDITED_FILE);
    ID3v2_write_tag(EDITED_FILE, tag);
    buffer = ID3v2_write_tag_to_buffer(tag, &size);
    assert(buffer != NULL);
    assert(size == ID3v2_TAG_HEADER_LENGTH + tag->header->tag_size);

    char* file_buffer = (char*) malloc(size * sizeof(char));
    FILE* fp = fopen(EDITED_FILE, "rb");
    assert(fread(file_buffer, sizeof(char), size, fp) == (size_t) size);
    fclose(fp);
    assert(memcmp(file_buffer, buffer, size) == 0);
    free(file_buffer);
    free(buffer);

    // One byte more than what fits in the size of a tag
    tag->header->tag_size = 0x10000000;
    assert(ID3v2_write_tag_to_buffer(tag, &size) == NULL);
    assert(size == 0);
    assert(ID3v2_write_tag_to_buffer(NULL, &size) == NULL);

    // Clean up
    remove(EDITED_FILE);
    ID3v2_Tag_free(tag);

    printf("SET TEST WRITE TO BUFFER: OK\n");
}

static long get_file_size(const char* file_name)
{
    FILE* fp = fopen(file_name, "rb");
    fseek(fp, 0L, SEEK_END);
    const long size = ftell(fp);
    fclose(fp);

    return size;
}

static void padding_test()
{
    clone_file(NO_TAG_FILE, EDITED_FILE);
    const long audio_size = get_file_size(EDITED_FILE);

    // A new tag is written with the default padding
    ID3v2_Tag* tag = ID3v2_Tag_new_empty();
    ID3v2_Tag_set_title(tag, "Title");
    const int frames_size = get_frames_size(tag);
    ID3v2_write_tag(EDITED_FILE, tag);
    ID3v2_Tag_free(tag);

    const int tag_size = frames_size + ID3v2_TAG_DEFAULT_PADDING_LENGTH;
    const long file_size = get_file_size(EDITED_FILE);
    assert(file_size == audio_size + ID3v2_TAG_HEADER_LENGTH + tag_size);

    tag = ID3v2_read_tag(EDITED_FILE);
    assert(tag->header->tag_size == tag_size);
    assert(tag->padding_size == ID3v2_TAG_DEFAULT_PADDING_LENGTH);

    // Frames that fit in the padding use it, and the file keeps its size
    ID3v2_Tag_set_title(tag, "Longer Title");
    ID3v2_Tag_set_artist(tag, "Artist");
    const int bigger_frames_size = get_frames_size(tag);
    ID3v2_write_tag(EDITED_FILE, tag);
    ID3v2_Tag_free(tag);

    assert(get_file_size(EDITED_FILE) == file_size);

    tag = ID3v2_read_tag(EDITED_FILE);
    assert(tag->header->tag_size == tag_size);
    assert(tag->padding_size == tag_size - bigger_frames_size);
    assert_text_frame(
        ID3v2_Tag_get_title_frame(tag),
        &(ID3v2_TextFrameInput){
            .id = ID3v2_TITLE_FRAME_ID,
            .flags = "\0\0",
            .text = "Longer Title",
        }
    );
    assert(ID3v2_Tag_get_artist_frame(tag) != NULL);

    // The ones that don't fit make the tag grow, with the default padding again
    char text[ID3v2_TAG_DEFAULT_PADDING_LENGTH + 1];
    memset(text, 'a', ID3v2_TAG_DEFAULT_PADDING_LENGTH);
    text[ID3v2_TAG_DEFAULT_PADDING_LENGTH] = '\0';
    ID3v2_Tag_set_album(tag, text);
    const int biggest_frames_size = get_frames_size(tag);
    ID3v2_write_tag(EDITED_FILE, tag);
    ID3v2_Tag_free(tag);

    tag = ID3v2_read_tag(EDITED_FILE);
    assert(tag->header->tag_size == biggest_frames_size + ID3v2_TAG_DEFAULT_PADDING_LENGTH);
    assert(tag->padding_size == ID3v2_TAG_DEFAULT_PADDING_LENGTH);
    assert(strcmp(ID3v2_Tag_get_album_frame(tag)->data->text, text) == 0);
    ID3v2_Tag_free(tag);

    // The audio is still where it has to be
    ID3v2_delete_tag(EDITED_FILE);
    assert_same_file(NO_TAG_FILE, EDITED_FILE);

    // A tag can ask for more padding than the default
    const int padding_size = ID3v2_TAG_DEFAULT_PADDING_LENGTH * 2;
    tag = ID3v2_Tag_new(NULL, padding_size);
    assert(tag->padding_size == padding_size);
    assert(tag->header->tag_size == padding_size);
    ID3v2_Tag_set_title(tag, "Title");
    ID3v2_write_tag(EDITED_FILE, tag);
    ID3v2_Tag_free(tag);

    tag = ID3v2_read_tag(EDITED_FILE);
    assert(tag->header->tag_size == frames_size + padding_size);
    assert(tag->padding_size == padding_size);
    ID3v2_Tag_free(tag);

    remove(EDITED_FILE);

    printf("SET TEST PADDING: OK\n");
}

static void missing_file_test()
{
    ID3v2_Tag* tag = ID3v2_Tag_new_empty();
    ID3v2_Tag_set_title(tag, "Title");

    // Nothing to write to or delete from, but it can't crash or create the file
    ID3v2_write_tag("extra/missing/file.mp3", tag);
    ID3v2_write_tag("extra/missing_file.mp3", tag);
    ID3v2_delete_tag("extra/missing_file.mp3");

    FILE* fp = fopen("extra/missing_file.mp3", "rb");
    assert(fp == NULL);

    ID3v2_Tag_free(tag);

    printf("SET TEST MISSING FILE: OK\n");
}

void set_test_main()
{
    unicode_utils_test();
    edit_test();
    new_tag_test();
    text_frame_id_test();
    v24_tag_test();
    binary_frame_test(NO_TAG_FILE, 3);
    binary_frame_test(NO_TAG_FILE, 4);
    binary_frame_test(ORIGINAL_FILE, 3);
    write_to_buffer_test(3);
    write_to_buffer_test(4);
    missing_file_test();
    padding_test();
}
