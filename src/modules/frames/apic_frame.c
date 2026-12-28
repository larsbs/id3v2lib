/*
 * This file is part of id3v2lib library
 *
 * Copyright (c) Lars Ruiz
 *
 * For the full copyright and license information, please view the LICENSE
 * file that was distributed with this source code.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "modules/char_stream.private.h"
#include "modules/frame.private.h"
#include "modules/frame_header.private.h"
#include "modules/frame_ids.h"
#include "modules/picture_types.h"
#include "modules/utils.private.h"

#include "apic_frame.private.h"

ID3v2_ApicFrame* ApicFrame_new(
    const char* flags,
    const char* description,
    const char picture_type,
    const char* mime_type,
    const int picture_size,
    const char* data
)
{
    ID3v2_ApicFrame* frame = (ID3v2_ApicFrame*) malloc(sizeof(ID3v2_ApicFrame));

    frame->data = ApicFrameData_new(description, picture_type, mime_type, picture_size, data);

    const int description_size = ID3v2_strlent(description);
    const int mime_type_size = ID3v2_strlent(mime_type);
    const int frame_size = ID3v2_FRAME_ENCODING_LENGTH + mime_type_size +
                           ID3v2_APIC_FRAME_PICTURE_TYPE_LENGTH + description_size +
                           frame->data->picture_size;

    frame->header = FrameHeader_new(ID3v2_ALBUM_COVER_FRAME_ID, flags, frame_size);

    return frame;
}

ID3v2_ApicFrame* ApicFrame_parse(CharStream* frame_cs, const int id3_major_version)
{
    ID3v2_FrameHeader* header = FrameHeader_parse(frame_cs, id3_major_version);

    const char encoding = CharStream_getc(frame_cs);

    const int content_size = header->size - ID3v2_FRAME_ENCODING_LENGTH;
    char* content = CharStream_read_terminated(frame_cs, content_size);

    const char* mime_type = content;
    const int picture_type_offset = ID3v2_strlent(mime_type);
    const int description_offset =
        clamp_int(picture_type_offset + ID3v2_APIC_FRAME_PICTURE_TYPE_LENGTH, 0, content_size);
    int description_size;
    char* description =
        copy_string_with_bom(content + description_offset, encoding, &description_size);
    const int pic_data_offset = description_offset + description_size;

    if (pic_data_offset > content_size)
    {
        // The mime type or the description take the whole frame. It's malformed, skip it
        free(description);
        free(content);
        FrameHeader_free(header);
        return NULL;
    }

    const char picture_type = content[picture_type_offset];
    const char* pic_data = content + pic_data_offset;
    const int pic_size = content_size - pic_data_offset;

    ID3v2_ApicFrame* frame =
        ApicFrame_new(header->flags, description, picture_type, mime_type, pic_size, pic_data);
    if (encoding == ID3v2_ENCODING_UTF8) frame->data->encoding = encoding;

    FrameHeader_free(header); // we only needed the header to parse the data

    free(description);
    free(content);

    return frame;
}

CharStream* ApicFrame_to_char_stream(ID3v2_ApicFrame* frame, const int id3_major_version)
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
    CharStream_write(frame_cs, frame->data->mime_type, ID3v2_strlent(frame->data->mime_type));
    CharStream_write(frame_cs, &frame->data->picture_type, ID3v2_APIC_FRAME_PICTURE_TYPE_LENGTH);
    CharStream_write(frame_cs, frame->data->description, ID3v2_strlent(frame->data->description));
    CharStream_write(frame_cs, frame->data->data, frame->data->picture_size);

    return frame_cs;
}

void ApicFrame_free(ID3v2_ApicFrame* frame)
{
    FrameHeader_free(frame->header);
    free(frame->data->data);
    free(frame->data->description);
    free(frame->data->mime_type);
    free(frame->data);
    free(frame);
}

ID3v2_ApicFrameData* ApicFrameData_new(
    const char* description,
    const char picture_type,
    const char* mime_type,
    const int picture_size,
    const char* picture_data
)
{
    ID3v2_ApicFrameData* data = (ID3v2_ApicFrameData*) malloc(sizeof(ID3v2_ApicFrameData));

    const char encoding = string_has_bom(description) ? ID3v2_ENCODING_UNICODE : ID3v2_ENCODING_ISO;
    data->encoding = encoding;

    const int desc_size = ID3v2_strlent(description);
    data->description = (char*) malloc(desc_size * sizeof(char));
    memcpy(data->description, description, desc_size);

    const int mime_type_size = ID3v2_strlent(mime_type);
    data->mime_type = (char*) malloc(mime_type_size * sizeof(char));
    memcpy(data->mime_type, mime_type, mime_type_size);

    data->picture_type = picture_type;

    data->picture_size = picture_size;

    data->data = (char*) malloc(picture_size * sizeof(char));
    memcpy(data->data, picture_data, picture_size);

    return data;
}