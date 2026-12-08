#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>

#include "types.h"

/*
 * Structure to store information of
 * decoding steg Image
 * Info about output and intermediate data is
 * also stored
 */

typedef struct _DecodeInfo
{
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char *decode_image_fname;
    FILE *fptr_decode_image;

    char extn_secret_file[5];
    int extn_size;

    long size_secret_file;

} DecodeInfo;


/* Read and validate decode arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Open required files */
Status open_files2(DecodeInfo *decInfo);

/* Decode magic string */
Status decode_magic_string(DecodeInfo *decInfo);

/* Decode extension size */
Status decode_secret_file_extn_size(int *size, DecodeInfo *decInfo);

/* Decode extension */
Status decode_secret_file_extn(char *file_extn, DecodeInfo *decInfo);

/* Decode secret file size */
Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo);

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Decode a byte from image buffer */
Status decode_byte_from_lsb(char *data, char *image_buffer);

/* Decode size from image buffer */
Status decode_size_from_lsb(int *size, char *image_buffer);

#endif