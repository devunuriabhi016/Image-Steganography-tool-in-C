#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"


typedef struct _DecodeInfo
{
    /* Destination Image */
    char *dest_image_fname;
    FILE *fptr_dest_image;

    char extn_secret_file[5];
    int extn_size;


    /* Magic String */
    char magic_string[20];
    int magic_size;

} DecodeInfo;


/* Check operation type */
OperationType check_operation_type(char *argv[]);


/* Check that the file is a 24 bit BMP with a 54 byte header */
Status check_bmp_format(FILE *fptr_image);


/* Validate decode arguments */
Status read_and_validate_decode_args(char *argv[],DecodeInfo *decInfo);


/* Open decode file */
Status open_decode_file(DecodeInfo *decInfo);


/* Main decoding */
Status do_decoding(DecodeInfo *decInfo);


/* Decode 32 bits into integer */
Status decode_byte_to_lsb(int *data,DecodeInfo *decInfo);


/* Decode characters/data */
Status decode_data_to_image(char *buffer,int size,DecodeInfo *decInfo);

#endif