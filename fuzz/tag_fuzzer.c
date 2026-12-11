/*
 * This file is part of id3v2lib library
 *
 * Copyright (c) Lars Ruiz
 *
 * For the full copyright and license information, please view the LICENSE
 * file that was distributed with this source code.
 */

#include <stddef.h>
#include <stdint.h>

#include "id3v2lib.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    ID3v2_Tag* tag = ID3v2_read_tag_from_buffer((const char*) data, (int) size);
    if (tag == NULL) return 0;

    ID3v2_Tag_get_title_frame(tag);
    ID3v2_Tag_get_comment_frame(tag);
    ID3v2_Tag_get_album_cover_frame(tag);

    ID3v2_FrameList* comment_frames = ID3v2_Tag_get_comment_frames(tag);
    ID3v2_FrameList_unlink(comment_frames);

    ID3v2_FrameList* apic_frames = ID3v2_Tag_get_apic_frames(tag);
    ID3v2_FrameList_unlink(apic_frames);

    ID3v2_Tag_free(tag);

    return 0;
}
