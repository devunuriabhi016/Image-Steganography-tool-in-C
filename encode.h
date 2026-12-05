#ifndef ENCODE_H
#define ENCODE_H

#include <stdio.h>
#include "types.h"

#define MAX_SECRET_BUF_SIZE 100
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 5

typedef struct _EncodeInfo
{
    /* Source Image info */
    char *src_image_fname;
    FILE *fptr_src_image;

    uint image_capacity;
    uint bits_per_pixel;

    char image_data[MAX_IMAGE_BUF_SIZE];

    /* Secret File Info */
    char *secret_fname;
    FILE *fptr_secret;

    char extn_secret_file[MAX_FILE_SUFFIX];
    int extn_secret_file_size;

    /* +1 so the data can always end with a '\0' */
    char secret_data[MAX_SECRET_BUF_SIZE + 1];
    long size_secret_file;

    /* Stego Image Info */
    char *stego_image_fname;
    FILE *fptr_stego_image;

    /* Magic String */
    char magic_string[20];
    int magic_size;

} EncodeInfo;


/* Check operation type */
OperationType check_operation_type(char *argv[]);

/* Read and validate Encode args */
Status read_and_validate_encode_args(char *argv[],
                                     EncodeInfo *encInfo);

/* Perform encoding */
Status do_encoding(EncodeInfo *encInfo);

/* Get file pointers */
Status open_files(EncodeInfo *encInfo);

/* Check capacity */
Status check_capacity(EncodeInfo *encInfo);

/* Check that the file is a 24 bit BMP with a 54 byte header */
Status check_bmp_format(FILE *fptr_image);

/* Get image size */
uint get_image_size_for_bmp(FILE *fptr_image);

/* Get file size */
uint get_file_size(FILE *fptr);

/* Copy BMP header */
Status copy_bmp_header(FILE *fptr_src_image,
                       FILE *fptr_dest_image);


/* Magic string size */
Status encode_magic_string_size(int file_size,
                                EncodeInfo *encInfo);

/* Magic string */
Status encode_magic_string(char *magic_string,
                           EncodeInfo *encInfo);


/* Secret file extension */
Status encode_secret_file_extn(const char *file_extn,
                               EncodeInfo *encInfo);

/* Secret file extension size */
Status encode_secret_file_extn_size(int file_size,
                                    EncodeInfo *encInfo);


/* Secret file data size */
Status encode_secret_file_data_size(int file_size,
                                    EncodeInfo *encInfo);

/* Secret file data */
Status encode_secret_file_data(const char *secret_file,
                               EncodeInfo *encInfo);


/* Encode data */
Status encode_data_to_image(const char *buffer,
                            EncodeInfo *encInfo);

/* Encode integer into image LSB */
Status encode_byte_to_lsb(int n,
                          EncodeInfo *encInfo);


/* Copy remaining image data */
Status copy_remaining_img_data(FILE *fptr_src,
                               FILE *fptr_dest);

#endif