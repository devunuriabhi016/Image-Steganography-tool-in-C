#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "decode.h"

static void print_usage(void)
{
    printf("Usage:\n");
    printf("  Encode : ./a.out -e <source.bmp> <secret.txt> [output.bmp]\n");
    printf("  Decode : ./a.out -d <stego.bmp>\n");
}

int main(int argc, char **argv)
{
    /* We need at least an option and one file name */
    if(argc < 3)
    {
        print_usage();
        return e_failure;
    }

    OperationType op = check_operation_type(argv);

    if(op == e_encode)
    {
        if(argc < 4 || argc > 5)
        {
            print_usage();
            return e_failure;
        }

        printf("you chose encoding\n");

        //structure variable
        EncodeInfo encInfo;

        if(read_and_validate_encode_args(argv,&encInfo)==e_success)
        {
            printf("read and validate is successful\n");

            if(do_encoding(&encInfo) == e_failure)
            {
                printf("Encoding failed\n");
                return e_failure;
            }

            printf("Encoding completed successfully\n");
        }
        else
        {
            printf("read and validate is un-successful\n");
            return e_failure;
        }
    }

    else if(op == e_decode)
    {
        if(argc != 3)
        {
            print_usage();
            return e_failure;
        }

        printf("you chose decoding\n");
        DecodeInfo decInfo;

        if(read_and_validate_decode_args(argv,&decInfo)==e_success)
        {
            printf("read and validate is successful\n");

            if(do_decoding(&decInfo) == e_failure)
            {
                printf("Decoding failed\n");
                return e_failure;
            }

            printf("Decoding completed successfully\n");
        }
        else
        {
            printf("read and validate is un-successful\n");
            return e_failure;
        }
    }

    else
    {
        printf("Invalid input\n");
        print_usage();
        return e_failure;
    }

    return e_success;
}