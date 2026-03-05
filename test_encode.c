#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

int main(int argc, char *argv[])
{
    if(argc < 3)
    {
        printf("Invalid Input\n");
        printf("For Encoding: \n ./a.out -e beautiful.bmp secret.txt [stego.bmp]\n");;
        printf("For Decoding: \n ./a.out -d stego.bmp decoded.txt\n");
        return -1;
    }

    int ret = check_operation_type(argv);  
    
    if(ret == e_encode)
    {
        EncodeInfo E1;
        printf("Selected Encoding\n");
        if(read_and_validate_encode_args(argv, &E1) == e_success)
        {
            printf("INFO : Read and validate encode args are success\n");
            if(do_encoding(&E1) == e_success)
            {
                printf("Info :Encoding is success\n");
            }
            else
            {
                 printf("Failed to encode\n");
                 return 0;
            }
        }
        else
        {
            printf("Read and validate encode args are failure\n");
            return 0;
        }
    }
    else if(ret == e_decode)
    {
        DecodeInfo D1;
        printf("Selected Decoding\n");
        if(read_and_validate_decode_args(argv, &D1) == e_success)
        {
            printf("INFO : Read and validate decode args are success\n");
            if(do_decoding(&D1) == e_success)
            {
                printf("Info :Decoding is success\n");
            }
            else
            {
                 printf("Failed to decode\n");
                 return 0;
            }
        }
        else
        {
            printf("Read and validate decode args are failure\n");
            return 0;
        }
    }
    else
    {
        printf("Invalid Input\n");
    }

    return 0;
}

OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if(strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else
    {
         return  e_unsupported;
    }
}