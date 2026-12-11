/*
 * This file is part of id3v2lib library
 *
 * Copyright (c) Lars Ruiz
 *
 * For the full copyright and license information, please view the LICENSE
 * file that was distributed with this source code.
 */

#ifndef id3v2lib_text_frame_h
#define id3v2lib_text_frame_h

typedef struct _ID3v2_FrameHeader ID3v2_FrameHeader;

/**
 * Some frames have several strings, like TXXX (a description and a value) or the ones with
 * several values in v2.4. In that case, text has all of them one after another, each one with
 * its string termination character, and size is the size of them all.
 */
typedef struct _ID3v2_TextFrameData
{
    int size;
    char encoding;
    char* text;
} ID3v2_TextFrameData;

typedef struct _ID3v2_TextFrame
{
    ID3v2_FrameHeader* header;
    ID3v2_TextFrameData* data;
} ID3v2_TextFrame;

#endif
