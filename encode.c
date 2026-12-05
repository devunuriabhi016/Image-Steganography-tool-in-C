#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "encode.h"
#include "types.h"


/* 1 if name ends with ext (for example ".bmp"), otherwise 0 */
static int has_extension(const char *name, const char *ext)
{
    size_t n = strlen(name);
    size_t e = strlen(ext);

    return n > e && strcmp(name + n - e, ext) == 0;
}


/* Close every file that is open */
static void close_encode_files(EncodeInfo *encInfo)
{
    if (encInfo->fptr_src_image != NULL)
    {
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
    }

    if (encInfo->fptr_secret != NULL)
    {
        fclose(encInfo->fptr_secret);
        encInfo->fptr_secret = NULL;
    }

    if (encInfo->fptr_stego_image != NULL)
    {
        fclose(encInfo->fptr_stego_image);
        encInfo->fptr_stego_image = NULL;
    }
}


OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}


Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    if (argv[2] != NULL && has_extension(argv[2], ".bmp"))
    {
        printf("the file is (.bmp) present\n");
        printf(".bmp is storing in the structure\n");

        encInfo->src_image_fname = argv[2];

        if (argv[3] != NULL && has_extension(argv[3], ".txt"))
        {
            printf("the comparison has done\n");
            printf("it is .txt file\n");

            encInfo->secret_fname = argv[3];

            strcpy(encInfo->extn_secret_file, ".txt");

            /* IMPORTANT */
            encInfo->extn_secret_file_size =
                strlen(encInfo->extn_secret_file);


            if (argv[4] == NULL)
            {
                printf("you have not mention the output file name\n");
                printf("default output file: stego.bmp\n");

                encInfo->stego_image_fname = "stego.bmp";
            }
            else
            {
                if (has_extension(argv[4], ".bmp"))
                {
                    printf("the file is (.bmp) present\n");
                    printf(".bmp is storing in the structure\n");

                    encInfo->stego_image_fname = argv[4];
                }
                else
                {
                    printf("the file is (.bmp) NOT--present\n");
                    return e_failure;
                }
            }

            /* The output must not be the source: opening it would erase it */
            if (strcmp(encInfo->src_image_fname,
                       encInfo->stego_image_fname) == 0)
            {
                printf("output file must be different from the source image\n");
                return e_failure;
            }
        }
        else
        {
            printf("this is not a .txt file\n");
            return e_failure;
        }
    }
    else
    {
        printf("this is not a .bmp file\n");
        return e_failure;
    }

    return e_success;
}


Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_failure)
    {
        printf("in opening the files, there is a error\n");
        return e_failure;
    }


    if (check_capacity(encInfo) == e_failure)
    {
        printf("in check capacity, there is a error\n");
        goto fail;
    }


    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
    {
        printf("error while coping to header\n");
        goto fail;
    }


    if (encode_magic_string_size(encInfo->magic_size,
                                 encInfo) == e_failure)
    {
        goto fail;
    }


    if (encode_magic_string(encInfo->magic_string,
                            encInfo) == e_failure)
    {
        goto fail;
    }


    if (encode_secret_file_extn_size(encInfo->extn_secret_file_size,
                                     encInfo) == e_failure)
    {
        goto fail;
    }


    if (encode_secret_file_extn(encInfo->extn_secret_file,
                                encInfo) == e_failure)
    {
        goto fail;
    }


    if (encode_secret_file_data_size(encInfo->size_secret_file,
                                     encInfo) == e_failure)
    {
        goto fail;
    }


    if (encode_secret_file_data(encInfo->secret_data,
                                encInfo) == e_failure)
    {
        goto fail;
    }


    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_failure)
    {
        printf("error while copying remaining image data\n");
        goto fail;
    }


    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);

    if (fclose(encInfo->fptr_stego_image) != 0)
    {
        encInfo->fptr_src_image = NULL;
        encInfo->fptr_secret = NULL;
        encInfo->fptr_stego_image = NULL;
        printf("error while writing the stego image\n");
        remove(encInfo->stego_image_fname);
        return e_failure;
    }

    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    return e_success;

fail:
    /* Do not leave a half written image behind */
    close_encode_files(encInfo);
    remove(encInfo->stego_image_fname);
    return e_failure;
}


Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image =
        fopen(encInfo->src_image_fname, "rb");

    if (encInfo->fptr_src_image == NULL)
    {
        printf("ERROR: Unable to open file %s\n",
               encInfo->src_image_fname);

        return e_failure;
    }


    encInfo->fptr_secret =
        fopen(encInfo->secret_fname, "r");

    if (encInfo->fptr_secret == NULL)
    {
        printf("ERROR: Unable to open file %s\n",
               encInfo->secret_fname);

        close_encode_files(encInfo);
        return e_failure;
    }


    encInfo->fptr_stego_image =
        fopen(encInfo->stego_image_fname, "wb");

    if (encInfo->fptr_stego_image == NULL)
    {
        printf("ERROR: Unable to open file %s\n",
               encInfo->stego_image_fname);

        close_encode_files(encInfo);
        return e_failure;
    }


    return e_success;
}


Status check_bmp_format(FILE *fptr_image)
{
    unsigned char h[54];

    rewind(fptr_image);

    if (fread(h, 1, 54, fptr_image) != 54)
    {
        printf("the image is too small to be a BMP\n");
        return e_failure;
    }

    unsigned int offset = h[10] | (h[11] << 8) | (h[12] << 16) |
                          ((unsigned int)h[13] << 24);
    unsigned int bpp = h[28] | (h[29] << 8);
    unsigned int compression = h[30] | (h[31] << 8) | (h[32] << 16) |
                               ((unsigned int)h[33] << 24);

    if (h[0] != 'B' || h[1] != 'M' || h[14] != 40 ||
        offset != 54 || bpp != 24 || compression != 0)
    {
        printf("not supported: use a 24 bit BMP with a 54 byte header\n");
        return e_failure;
    }

    rewind(fptr_image);

    return e_success;
}


Status check_capacity(EncodeInfo *encInfo)
{
    if (check_bmp_format(encInfo->fptr_src_image) == e_failure)
    {
        return e_failure;
    }

    encInfo->image_capacity =
        get_image_size_for_bmp(encInfo->fptr_src_image);

    encInfo->size_secret_file =
        get_file_size(encInfo->fptr_secret);

    if (encInfo->size_secret_file > MAX_SECRET_BUF_SIZE)
    {
        printf("secret file is too big (maximum %d bytes)\n",
               MAX_SECRET_BUF_SIZE);

        return e_failure;
    }

    rewind(encInfo->fptr_secret);

    if (fread(encInfo->secret_data,
              1,
              encInfo->size_secret_file,
              encInfo->fptr_secret) != (size_t)encInfo->size_secret_file)
    {
        printf("cannot read the secret file\n");
        return e_failure;
    }

    /* End the data with a '\0' so only the real data is encoded */
    encInfo->secret_data[encInfo->size_secret_file] = '\0';

    if (strlen(encInfo->secret_data) != (size_t)encInfo->size_secret_file)
    {
        printf("secret file must be plain text\n");
        return e_failure;
    }

    printf("enter the magic string: ");

    if (scanf(" %19[^\n]", encInfo->magic_string) != 1)
    {
        printf("no magic string entered\n");
        return e_failure;
    }

    /* More than 19 characters is not allowed */
    int c = getchar();

    if (c != '\n' && c != EOF)
    {
        printf("magic string is too long (maximum 19 characters)\n");
        return e_failure;
    }

    encInfo->magic_size =
        strlen(encInfo->magic_string);

    uint size_of_info;

    size_of_info =
        sizeof(int)
        + strlen(encInfo->magic_string)
        + sizeof(int)
        + strlen(encInfo->extn_secret_file)
        + sizeof(int)
        + encInfo->size_secret_file;

    if (size_of_info * 8 < encInfo->image_capacity)
    {
        return e_success;
    }

    printf("the image is too small for this secret file\n");

    return e_failure;
}


uint get_image_size_for_bmp(FILE *fptr_image)
{
    int width, height;


    fseek(fptr_image, 18, SEEK_SET);


    if (fread(&width, sizeof(int), 1, fptr_image) != 1)
    {
        rewind(fptr_image);
        return 0;
    }

    printf("width = %d\n", width);


    if (fread(&height, sizeof(int), 1, fptr_image) != 1)
    {
        rewind(fptr_image);
        return 0;
    }

    /* A negative height only means the rows are stored top to bottom */
    if (height < 0)
    {
        height = -height;
    }

    printf("height = %d\n", height);


    rewind(fptr_image);


    if (width <= 0 || height == 0)
    {
        return 0;
    }

    return (uint)width * (uint)height * 3;
}


uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);

    uint secret_size = ftell(fptr);

    rewind(fptr);

    return secret_size;
}


Status copy_bmp_header(FILE *fptr_src_image,
                       FILE *fptr_dest_image)
{
    char buffer[54];


    rewind(fptr_src_image);


    if (fread(buffer, 54, 1, fptr_src_image) != 1)
    {
        return e_failure;
    }


    if (fwrite(buffer, 54, 1, fptr_dest_image) != 1)
    {
        return e_failure;
    }


    printf("header completed successfully\n");

    return e_success;
}


Status encode_magic_string_size(int file_size,
                                EncodeInfo *encInfo)
{
    if (encode_byte_to_lsb(file_size, encInfo) == e_success)
    {
        printf("encoded magic string size completed\n");
    }
    else
    {
        printf("encoded magic string size not completed\n");
        return e_failure;
    }

    return e_success;
}


Status encode_magic_string(char *magic_string,
                           EncodeInfo *encInfo)
{
    if (encode_data_to_image(magic_string, encInfo) == e_success)
    {
        printf("encoded magic string completed\n");
    }
    else
    {
        printf("encoded magic string not completed\n");
        return e_failure;
    }

    return e_success;
}


Status encode_secret_file_extn_size(int file_size,
                                    EncodeInfo *encInfo)
{
    if (encode_byte_to_lsb(file_size, encInfo) == e_success)
    {
        printf("encoded secret_file_extn_size completed\n");
    }
    else
    {
        printf("encoded secret_file_extn_size not completed\n");
        return e_failure;
    }

    return e_success;
}


Status encode_secret_file_extn(const char *file_extn,
                               EncodeInfo *encInfo)
{
    if (encode_data_to_image(file_extn, encInfo) == e_success)
    {
        printf("encoded secret_file_extn completed\n");
    }
    else
    {
        printf("encoded secret_file_extn not completed\n");
        return e_failure;
    }

    return e_success;
}


Status encode_secret_file_data_size(int file_size,
                                    EncodeInfo *encInfo)
{
    if (encode_byte_to_lsb(file_size, encInfo) == e_success)
    {
        printf("encoded secret_file_data_size completed\n");
    }
    else
    {
        printf("encoded secret_file_data_size not completed\n");
        return e_failure;
    }

    return e_success;
}


Status encode_secret_file_data(const char *secret_file,
                               EncodeInfo *encInfo)
{
    if (encode_data_to_image(secret_file, encInfo) == e_success)
    {
        printf("encoded secret_file_data completed\n");
    }
    else
    {
        printf("encoded secret_file_data not completed\n");
        return e_failure;
    }

    return e_success;
}


Status encode_byte_to_lsb(int n,
                          EncodeInfo *encInfo)
{
    char arr[32];


    if (fread(arr, 1, 32,
              encInfo->fptr_src_image) != 32)
    {
        return e_failure;
    }


    for (int i = 0; i < 32; i++)
    {
        int bit = (n >> i) & 1;


        arr[i] = arr[i] & (~1);

        arr[i] = arr[i] | bit;
    }


    if (fwrite(arr, 1, 32,
               encInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }


    return e_success;
}


Status encode_data_to_image(const char *buffer,
                            EncodeInfo *encInfo)
{
    char arr[8];


    for (int j = 0; buffer[j] != '\0'; j++)
    {
        char ch = buffer[j];


        if (fread(arr, 1, 8,
                  encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }


        for (int i = 0; i < 8; i++)
        {
            int bit = (ch >> i) & 1;


            arr[i] = arr[i] & (~1);

            arr[i] = arr[i] | bit;
        }


        if (fwrite(arr, 1, 8,
                   encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }


    return e_success;
}


Status copy_remaining_img_data(FILE *fptr_src,
                               FILE *fptr_dest)
{
    char buffer[4096];
    size_t n;


    while ((n = fread(buffer, 1, sizeof(buffer), fptr_src)) > 0)
    {
        if (fwrite(buffer, 1, n, fptr_dest) != n)
        {
            return e_failure;
        }
    }


    return e_success;
}