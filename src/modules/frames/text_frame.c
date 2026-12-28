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
#include <string.h>

#include "modules/char_stream.private.h"
#include "modules/frame.private.h"
#include "modules/frame_header.private.h"
#include "modules/utils.private.h"

#include "text_frame.private.h"

ID3v2_TextFrame* TextFrame_new(const char* id, const char* flags, const char* text)
{
    ID3v2_TextFrame* frame = (ID3v2_TextFrame*) malloc(sizeof(ID3v2_TextFrame));

    frame->data = TextFrameData_new(text);

    const int frame_size = ID3v2_FRAME_ENCODING_LENGTH + frame->data->size;
    frame->header = FrameHeader_new(id, flags, frame_size);

    return frame;
}

/**
 * Computes the size of all the strings in a text, including the string termination character
 * of the last one. Any other null character at the end is ignored.
 */
static int get_strings_size(const char* text, const int text_size, const char encoding)
{
    const bool is_utf16 = encoding == ID3v2_ENCODING_UNICODE || encoding == ID3v2_ENCODING_UTF16_BE;
    const int character_size = is_utf16 ? 2 : 1;
    int size = text_size + (text_size % character_size);

    while (size > 0 && memcmp(text + size - character_size, "\0\0", character_size) == 0)
    {
        size -= character_size;
    }

    return size + character_size;
}

ID3v2_TextFrame* TextFrame_parse(CharStream* frame_cs, const int id3_major_version)
{
    ID3v2_FrameHeader* header = FrameHeader_parse(frame_cs, id3_major_version);

    const char encoding = CharStream_getc(frame_cs);
    const int text_size = header->size - ID3v2_FRAME_ENCODING_LENGTH;
    char* text = CharStream_read_terminated(frame_cs, text_size);

    ID3v2_TextFrame* frame = TextFrame_new(header->id, header->flags, text);
    const int strings_size = get_strings_size(text, text_size, encoding);

    if (strings_size > frame->data->size)
    {
        // There are more strings after the first one, keep them all
        free(frame->data->text);
        frame->data->text = (char*) malloc(strings_size * sizeof(char));
        memcpy(frame->data->text, text, strings_size);
        frame->data->size = strings_size;
        frame->data->encoding = encoding;
        frame->header->size = ID3v2_FRAME_ENCODING_LENGTH + strings_size;
    }
    else if (encoding == ID3v2_ENCODING_UTF8)
    {
        frame->data->encoding = encoding;
    }

    FrameHeader_free(header); // we only needed the header to parse the data

    free(text);

    return frame;
}

CharStream* TextFrame_to_char_stream(ID3v2_TextFrame* frame, const int id3_major_version)
{
    if (frame == NULL) return NULL;

    CharStream* frame_header_cs = FrameHeader_to_char_stream(frame->header, id3_major_version);
    CharStream* frame_cs = CharStream_new(frame->header->size + ID3v2_FRAME_HEADER_LENGTH);

    if (frame_header_cs == NULL || frame_cs == NULL)
    {
        CharStream_free(frame_header_cs);
        CharStream_free(frame_cs);
        return NULL;
    }

    // Header
    CharStream_write(frame_cs, frame_header_cs->stream, frame_header_cs->size);
    CharStream_free(frame_header_cs);

    // Data
    CharStream_write(frame_cs, &frame->data->encoding, ID3v2_FRAME_ENCODING_LENGTH);
    CharStream_write(frame_cs, frame->data->text, frame->data->size);

    return frame_cs;
}

void TextFrame_free(ID3v2_TextFrame* frame)
{
    FrameHeader_free(frame->header);
    free(frame->data->text);
    free(frame->data);
    free(frame);
}

ID3v2_TextFrameData* TextFrameData_new(const char* text)
{
    const char encoding = string_has_bom(text) ? ID3v2_ENCODING_UNICODE : ID3v2_ENCODING_ISO;
    const int str_termination_size = encoding == ID3v2_ENCODING_ISO ? 1 : 2;
    const int size = ID3v2_strlen(text) + str_termination_size;

    ID3v2_TextFrameData* data = (ID3v2_TextFrameData*) malloc(sizeof(ID3v2_TextFrameData));
    data->text = (char*) malloc(size * sizeof(char));

    data->encoding = encoding;
    data->size = size;
    memcpy(data->text, text, size);

    return data;
}
