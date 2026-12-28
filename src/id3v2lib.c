/*
 * This file is part of id3v2lib library
 *
 * Copyright (c) Lars Ruiz
 *
 * For the full copyright and license information, please view the LICENSE
 * file that was distributed with this source code.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "modules/char_stream.private.h"
#include "modules/frame.private.h"
#include "modules/frame_list.private.h"
#include "modules/tag.private.h"
#include "modules/tag_header.private.h"
#include "modules/utils.private.h"

#include "id3v2lib.h"

#define COPY_BUFFER_LENGTH 4096
// Syncsafe integers only have 28 bits
#define MAX_TAG_SIZE 0x0FFFFFFF

/**
 * Copies everything from the current position of src to the current position of dest.
 */
static bool copy_file_contents(FILE* src, FILE* dest)
{
    char buffer[COPY_BUFFER_LENGTH];
    size_t bytes_read = 0;

    while ((bytes_read = fread(buffer, sizeof(char), COPY_BUFFER_LENGTH, src)) > 0)
    {
        if (fwrite(buffer, sizeof(char), bytes_read, dest) != bytes_read) return false;
    }

    return ferror(src) == 0;
}

/**
 * Replaces the contents of the file with the ones of the temp file.
 */
static void replace_file_contents(const char* file_name, FILE* temp_fp)
{
    FILE* dest_fp = fopen(file_name, "w+b");

    if (dest_fp == NULL) return;

    fseek(temp_fp, 0L, SEEK_SET);
    copy_file_contents(temp_fp, dest_fp);
    fclose(dest_fp);
}

ID3v2_TagHeader* ID3v2_read_tag_header(const char* file_name)
{
    FILE* fp = fopen(file_name, "rb");
    char tag_header_buffer[ID3v2_TAG_HEADER_LENGTH];

    if (fp == NULL) return NULL;

    const int bytes_read = fread(tag_header_buffer, sizeof(char), ID3v2_TAG_HEADER_LENGTH, fp);
    fclose(fp);

    if (bytes_read < ID3v2_TAG_HEADER_LENGTH) return NULL;

    return ID3v2_read_tag_header_from_buffer(tag_header_buffer);
}

ID3v2_TagHeader* ID3v2_read_tag_header_from_buffer(const char* buffer)
{
    CharStream* cs = CharStream_from_buffer(buffer, ID3v2_TAG_HEADER_LENGTH);
    ID3v2_TagHeader* header = TagHeader_parse(cs);
    CharStream_free(cs);
    return header;
}

ID3v2_Tag* ID3v2_read_tag(const char* file_name)
{
    ID3v2_TagHeader* tag_header = ID3v2_read_tag_header(file_name);

    if (tag_header == NULL) return NULL;

    FILE* file = fopen(file_name, "rb");
    int buffer_length = tag_header->tag_size + ID3v2_TAG_HEADER_LENGTH;
    char* tag_buffer = (char*) malloc((buffer_length) * sizeof(char));

    if (tag_buffer == NULL)
    {
        perror("Could not allocate buffer.");
        fclose(file);
        ID3v2_TagHeader_free(tag_header);
        return NULL;
    }

    // The file can be shorter than what its header says
    const int bytes_read = fread(tag_buffer, sizeof(char), buffer_length, file);
    fclose(file);

    ID3v2_Tag* tag = ID3v2_read_tag_from_buffer(tag_buffer, bytes_read);

    free(tag_buffer);
    ID3v2_TagHeader_free(tag_header);

    return tag;
}

ID3v2_Tag* ID3v2_read_tag_from_buffer(const char* tag_buffer, const int buffer_length)
{
    CharStream* tag_cs = CharStream_from_buffer(tag_buffer, buffer_length);
    ID3v2_Tag* tag = Tag_parse(tag_cs);
    CharStream_free(tag_cs);
    return tag;
}

void ID3v2_write_tag(const char* file_name, ID3v2_Tag* tag)
{
    if (tag == NULL) return;

    ID3v2_TagHeader* existing_tag_header = ID3v2_read_tag_header(file_name);
    const int original_size =
        existing_tag_header != NULL ? existing_tag_header->tag_size + ID3v2_TAG_HEADER_LENGTH : 0;
    free(existing_tag_header);

    int frames_size = 0;

    ID3v2_FrameList* frames = tag->frames;

    while (frames != NULL && frames->frame != NULL)
    {
        frames_size += frames->frame->header->size + ID3v2_FRAME_HEADER_LENGTH;
        frames = frames->next;
    }

    // If the frames fit in the tag that the file already has, the padding takes whatever is left
    // and the audio doesn't have to be moved. Unless that leaves more padding than the tag had
    const int max_padding_size = tag->padding_size > ID3v2_TAG_DEFAULT_PADDING_LENGTH
                                     ? tag->padding_size
                                     : ID3v2_TAG_DEFAULT_PADDING_LENGTH;
    const int available_size = original_size - ID3v2_TAG_HEADER_LENGTH - frames_size;
    const bool fits_in_place = available_size >= 0 && available_size <= max_padding_size;

    tag->padding_size = fits_in_place ? available_size : max_padding_size;
    tag->header->tag_size = frames_size + tag->padding_size;
    CharStream* tag_cs = Tag_to_char_stream(tag);

    if (tag_cs == NULL) return;

    if (fits_in_place)
    {
        FILE* dest_fp = fopen(file_name, "r+b");

        if (dest_fp != NULL)
        {
            fwrite(tag_cs->stream, sizeof(char), tag_cs->size, dest_fp);
            fclose(dest_fp);
        }

        CharStream_free(tag_cs);
        return;
    }

    // Perform operations on a temp file in case things go wrong
    FILE* dest_fp = fopen(file_name, "r+b");
    FILE* temp_fp = tmpfile();

    if (dest_fp == NULL || temp_fp == NULL)
    {
        if (dest_fp != NULL) fclose(dest_fp);
        if (temp_fp != NULL) fclose(temp_fp);
        CharStream_free(tag_cs);
        return;
    }

    // First write the tag to the temp file
    const bool is_tag_written =
        fwrite(tag_cs->stream, sizeof(char), tag_cs->size, temp_fp) == (size_t) tag_cs->size;
    CharStream_free(tag_cs);

    // And then, read the original audio data and copy it to
    // the temp file so it's located after the tag
    fseek(dest_fp, original_size, SEEK_SET); // move to the end of the original tag
    const bool is_audio_copied = is_tag_written && copy_file_contents(dest_fp, temp_fp);
    fclose(dest_fp);

    // Finally copy the temp file back into the destination file. If something
    // failed before this point, the original file is left as it was
    if (is_audio_copied) replace_file_contents(file_name, temp_fp);

    fclose(temp_fp);
}

char* ID3v2_write_tag_to_buffer(ID3v2_Tag* tag, int* buffer_size)
{
    *buffer_size = 0;

    if (tag == NULL || tag->header->tag_size > MAX_TAG_SIZE) return NULL;

    CharStream* tag_cs = Tag_to_char_stream(tag);

    if (tag_cs == NULL) return NULL;

    // The calling routine takes the bytes, so only the struct is freed
    char* buffer = tag_cs->stream;
    *buffer_size = tag_cs->size;
    free(tag_cs);

    return buffer;
}

void ID3v2_delete_tag(const char* file_name)
{
    ID3v2_TagHeader* tag_header = ID3v2_read_tag_header(file_name);

    if (tag_header == NULL) return;

    FILE* file_fp = fopen(file_name, "rb");
    FILE* temp_fp = tmpfile();

    if (file_fp == NULL || temp_fp == NULL)
    {
        if (file_fp != NULL) fclose(file_fp);
        if (temp_fp != NULL) fclose(temp_fp);
        ID3v2_TagHeader_free(tag_header);
        return;
    }

    fseek(file_fp, tag_header->tag_size + ID3v2_TAG_HEADER_LENGTH, SEEK_SET);
    ID3v2_TagHeader_free(tag_header);

    const bool is_audio_copied = copy_file_contents(file_fp, temp_fp);
    fclose(file_fp);

    // Finally copy the temp file back into the destination file
    if (is_audio_copied) replace_file_contents(file_name, temp_fp);

    fclose(temp_fp);
}
