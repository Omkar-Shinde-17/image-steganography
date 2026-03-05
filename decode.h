#ifndef DECODE_H
#define DECODE_H

#include<stdio.h>
#include<string.h>
#include "types.h"

typedef struct _DecodeInfo
{
    /* Stego Image info */
    char *stego_image_fname;
    FILE *fptr_stego_image;

    /* Output File info */
    char *output_fname;
    FILE *fptr_output;

    /* Other info */
    char extn_secret_file[MAX_FILE_SUFFIX];
    long size_secret_file;
    char image_data[MAX_IMAGE_BUF_SIZE];
    int size_secret_file_extn;
    char secret_data[10000];

} DecodeInfo;

/* Decoding function prototype */

/* Check operation type */
OperationType check_operation_type(char *argv[]);

/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status open_files_decode(DecodeInfo *decInfo);

/* Decode Magic String */
Status decode_magic_string(char *magic_string, DecodeInfo *decInfo);

/* Decode a byte into LSB of image data array */
char decode_data_from_lsb(char *image_buffer);

/* Decode function, which does the real decoding */
Status decode_size_from_image(char *data, int size, DecodeInfo *decInfo);

/*Creat output.txt file*/
Status creat_output_exen_file(DecodeInfo *decInfo);

/*Decode each byte from 8 LSBs.*/
Status decode_secret_data(DecodeInfo *decInfo);

/*Write secret data in output text file*/
Status write_decoded_data_to_file(DecodeInfo *decInfo);

#endif