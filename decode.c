#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "decode.h"
#include "types.h"


/* 1 if name ends with ext (for example ".bmp"), otherwise 0 */
static int has_extension(const char *name, const char *ext)
{
    size_t n = strlen(name);
    size_t e = strlen(ext);

    return n > e && strcmp(name + n - e, ext) == 0;
}


Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    decInfo->fptr_dest_image = NULL;

    if (argv[2] != NULL && has_extension(argv[2], ".bmp"))
    {
        printf("the file is (.bmp) present\n");
        printf(".bmp is storing in the structure\n");

        decInfo->dest_image_fname = argv[2];
    }
    else
    {
        printf("this is not a .bmp file\n");
        return e_failure;
    }

    return e_success;
}


Status open_decode_file(DecodeInfo *decInfo)
{
    decInfo->fptr_dest_image =
        fopen(decInfo->dest_image_fname, "rb");

    if (decInfo->fptr_dest_image == NULL)
    {
        printf("ERROR: Unable to open file %s\n",
               decInfo->dest_image_fname);

        return e_failure;
    }

    return e_success;
}


Status do_decoding(DecodeInfo *decInfo)
{
    int magic_size;
    int extn_size;
    int secret_file_size;

    char magic_string[100];
    char extn[20];

    char *secret_data = NULL;
    FILE *fptr_output = NULL;

    if (open_decode_file(decInfo) == e_failure)
    {
        printf("in opening the files, there is a error\n");
        return e_failure;
    }

    printf("successfully opened file\n");

    if (check_bmp_format(decInfo->fptr_dest_image) == e_failure)
    {
        goto fail;
    }

    fseek(decInfo->fptr_dest_image, 54, SEEK_SET);


    printf("Enter the magic string: ");

    if (scanf(" %19[^\n]", decInfo->magic_string) != 1)
    {
        printf("no magic string entered\n");
        goto fail;
    }

    /* More than 19 characters is not allowed */
    int c = getchar();

    if (c != '\n' && c != EOF)
    {
        printf("magic string is too long (maximum 19 characters)\n");
        goto fail;
    }

    decInfo->magic_size = strlen(decInfo->magic_string);


    /* Decode magic size */

    if (decode_byte_to_lsb(&magic_size, decInfo) == e_failure)
    {
        printf("decoded magic string size not completed\n");
        goto fail;
    }

    printf("decoded magic string size completed\n");


    /* Compare magic size */

    if (magic_size != decInfo->magic_size)
    {
        printf("user entered magic string size is not matching\n");
        goto fail;
    }


    /* Decode magic string */

    if (decode_data_to_image(magic_string,
                             magic_size,
                             decInfo) == e_failure)
    {
        printf("decoded magic string not completed\n");
        goto fail;
    }

    magic_string[magic_size] = '\0';

    printf("decoded magic string completed\n");


    /* Compare magic string */

    if (strcmp(magic_string, decInfo->magic_string) != 0)
    {
        printf("Magic string is not matching\n");
        goto fail;
    }

    printf("Magic string matched successfully\n");


    /* Decode extension size */

    if (decode_byte_to_lsb(&extn_size, decInfo) == e_failure)
    {
        printf("decoded secret file extension size not completed\n");
        goto fail;
    }

    printf("decoded secret file extension size completed\n");

    printf("extn_size -> %d\n", extn_size);

    /* The size comes from the image, so check it before using it */

    if (extn_size < 2 || extn_size >= (int)sizeof(extn))
    {
        printf("invalid secret file extension size\n");
        goto fail;
    }


    /* Decode extension */

    if (decode_data_to_image(extn,
                             extn_size,
                             decInfo) == e_failure)
    {
        printf("decoded secret file extension not completed\n");
        goto fail;
    }

    extn[extn_size] = '\0';

    /* Only accept something like .txt, never a path */

    if (extn[0] != '.' || strchr(extn, '/') != NULL ||
        strchr(extn, '\\') != NULL)
    {
        printf("invalid secret file extension\n");
        goto fail;
    }

    printf("decoded secret file extension completed\n");

    printf("Secret file extension : %s\n", extn);


    /* Decode secret file size */

    if (decode_byte_to_lsb(&secret_file_size, decInfo) == e_failure)
    {
        printf("decoded secret file data size not completed\n");
        goto fail;
    }

    printf("decoded secret file data size completed\n");

    printf("Secret file size : %d\n", secret_file_size);

    /* The data needs 8 image bytes for every secret byte */

    long here = ftell(decInfo->fptr_dest_image);

    fseek(decInfo->fptr_dest_image, 0, SEEK_END);

    long left = ftell(decInfo->fptr_dest_image) - here;

    fseek(decInfo->fptr_dest_image, here, SEEK_SET);

    if (secret_file_size < 0 || (long)secret_file_size * 8 > left)
    {
        printf("invalid secret file size\n");
        goto fail;
    }


    /* Allocate memory (+1 for the '\0' at the end) */

    secret_data = malloc((size_t)secret_file_size + 1);

    if (secret_data == NULL)
    {
        printf("Memory allocation failed\n");
        goto fail;
    }



    /* Decode secret data */

    if (decode_data_to_image(secret_data,
                             secret_file_size,
                             decInfo) == e_failure)
    {
        printf("decoded secret file data not completed\n");
        goto fail;
    }

    secret_data[secret_file_size] = '\0';

    printf("decoded secret file data completed\n");
    printf("%s\n",secret_data);


    /* Create output file */

    char output_fname[50];

    strcpy(output_fname, "output");
    strcat(output_fname, extn);


    fptr_output = fopen(output_fname, "wb");

    if (fptr_output == NULL)
    {
        printf("Unable to create output file\n");
        goto fail;
    }


    /* Write decoded data */

    if (fwrite(secret_data, 1, secret_file_size, fptr_output)
        != (size_t)secret_file_size)
    {
        printf("Unable to write the output file\n");
        goto fail;
    }

    fclose(fptr_output);

    printf("Decoded file successfully stored as %s\n",
           output_fname);


    free(secret_data);

    fclose(decInfo->fptr_dest_image);

    return e_success;

fail:
    if (fptr_output != NULL)
    {
        fclose(fptr_output);
    }

    free(secret_data);

    fclose(decInfo->fptr_dest_image);

    return e_failure;
}


Status decode_byte_to_lsb(int *data, DecodeInfo *decInfo)
{
    unsigned char arr[32];

    if (fread(arr, 1, 32,
              decInfo->fptr_dest_image) != 32)
    {
        return e_failure;
    }

    unsigned int value = 0;

    for (int i = 0; i < 32; i++)
    {
        unsigned int bit = arr[i] & 1;

        value = value | (bit << i);
    }

    *data = (int)value;

    return e_success;
}


Status decode_data_to_image(char *buffer,
                            int size,
                            DecodeInfo *decInfo)
{
    for (int j = 0; j < size; j++)
    {
        unsigned char arr[8];

        if (fread(arr, 1, 8,
                  decInfo->fptr_dest_image) != 8)
        {
            return e_failure;
        }

        unsigned char ch = 0;

        for (int i = 0; i < 8; i++)
        {
            int bit = arr[i] & 1;

            ch = ch | (bit << i);
        }

        buffer[j] = (char)ch;
    }

    return e_success;
}