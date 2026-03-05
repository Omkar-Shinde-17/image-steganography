#include <stdio.h>
#include "decode.h"
#include "types.h"
#include<string.h>
#include "common.h"

Status open_files_decode(DecodeInfo *decInfo)
{
    // Stego Image file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    // Do Error handling
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    // Do Error handling
    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->output_fname);
        fclose(decInfo->fptr_stego_image);
        return e_failure;
    }
    // No failure return e_success
    return e_success;
}

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if(strcmp(strstr(argv[2], ".bmp"), ".bmp") == 0)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    if(strcmp(strstr(argv[3], ".txt"), ".txt") == 0)
    {
        decInfo->output_fname = argv[3];
    }
    else
    {
        return e_failure;
    }
    if(argv[3] != NULL)
    {
       decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = "decoded.txt";
    }
    return e_success;
}

char decode_data_from_lsb(char *buffer)
{
    char data = 0;
    for(int i = 0; i < 8; i++)
    data |= (buffer[i] & 1) << i;
    return data;
}

Status decode_magic_string(char *magic_string, DecodeInfo *decInfo)
{
    if (!magic_string || !decInfo || !decInfo->fptr_stego_image)
        return e_failure;

    fseek(decInfo->fptr_stego_image, 54, SEEK_SET); // skip BMP header
    unsigned char buffer[8];

    for(int i = 0; i < MAGIC_STRING_LENGTH; i++) {
        if(fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8) return e_failure;
        magic_string[i] = decode_data_from_lsb(buffer);

    }
    magic_string[MAGIC_STRING_LENGTH] = '\0';
    return e_success;

}

Status decode_size_from_image(char *data, int size, DecodeInfo *decInfo)
{
    unsigned char buffer[8];
    for(int i = 0; i < MAX_FILE_SUFFIX - 1; i++)
    {
        if(fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
           return e_failure;
        }
        decInfo->extn_secret_file[i] = decode_data_from_lsb(buffer);
    }
    decInfo->extn_secret_file[MAX_FILE_SUFFIX - 1] = '\0';
    return e_success;
}

Status decode_size_from_lsb(int *size, DecodeInfo *decInfo)
{
    unsigned char buffer[8];
    *size = 0;

    for(int i = 0; i < sizeof(long); i++)
    {  
        if(fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
           return e_failure;
        }
           *size |= ((long)decode_data_from_lsb(buffer)) << (i * 8);
    }
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];
    int size = 0;

    // Read 32 bytes (each holds 1 bit)
    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        fprintf(stderr, "Error: Unexpected EOF while decoding extension size\n");
        return e_failure;
    }

    // Extract 1 bit from each byte
    for (int i = 0; i < 32; i++)
    {
        size |= ((buffer[i] & 1) << i);
    }

    decInfo->size_secret_file_extn = size;
    printf("Decoded secret file extension size: %d\n", size);

    return e_success;
}

Status decode_secret_file_extn(char *file_extn, DecodeInfo *decInfo)
{
    unsigned char buffer[8];
    int size = decInfo->size_secret_file_extn; // store this earlier when decoding extn size

    for (int i = 0; i < size; i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            fprintf(stderr, "Error: Unexpected EOF while decoding file extension\n");
            return e_failure;
        }
        file_extn[i] = decode_data_from_lsb(buffer);

    }
    file_extn[size] = '\0';
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    int size = 0;
    unsigned char buffer[8];
    printf("Debug: Decoding secret file size bytes:\n");
    for (int i = 0; i < sizeof(int); i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            fprintf(stderr, "Error: Unexpected EOF while decoding file size\n");
            return e_failure;
        }

        unsigned char byte = decode_data_from_lsb(buffer);
      //  printf("Byte %d: %u\n", i, byte);  // <--- debug print
        size |= (byte << (i * 8));
    }
    decInfo->size_secret_file = size;
    printf("Decoded secret file size: %d bytes\n", size);
    return e_success;
}

Status creat_output_exen_file(DecodeInfo *decInfo)
{
    // Close old output file if any
    if (decInfo->fptr_output != NULL)
        fclose(decInfo->fptr_output);

    // Open new file using decoded extension
    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to create output file %s\n", decInfo->output_fname);
        return e_failure;
    }

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        unsigned char buffer[8];

        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            fprintf(stderr, "Error: Unexpected EOF while decoding secret data\n");
            return e_failure;
        }

        unsigned char byte = decode_data_from_lsb(buffer);
        fwrite(&byte, 1, 1, decInfo->fptr_output);
    }

    fclose(decInfo->fptr_output);
    return e_success;
}

Status decode_secret_data(DecodeInfo *decInfo)
{
    unsigned char buffer[8];
    printf("Decoding secret data of size %ld bytes...\n", decInfo->size_secret_file);
    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            fprintf(stderr, "Error: Unexpected EOF while decoding secret data\n");
            return e_failure;
        }
        decInfo->secret_data[i] = decode_data_from_lsb(buffer);
    }
    // Fix for missing newline at end
    decInfo->secret_data[decInfo->size_secret_file - 1] = '\n';
    return e_success;
}

Status write_decoded_data_to_file(DecodeInfo *decInfo)
{
    if (decInfo->fptr_output == NULL)
    {
        fprintf(stderr, "Error: Output file not open\n");
        return e_failure;
    }
    fwrite(decInfo->secret_data, 1, decInfo->size_secret_file, decInfo->fptr_output);
    // Replace the last '\0' (if present) with '\n'
    if (decInfo->secret_data[decInfo->size_secret_file - 1] == '\0')
    {
        fseek(decInfo->fptr_output, -1, SEEK_END);
        fputc('\n', decInfo->fptr_output);
    }
    printf("Decoded data written successfully to output file.\n");
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    if (open_files_decode(decInfo) == e_success)
    {
        printf("Info : Files opened successfully\n");
        char magic_string[MAGIC_STRING_LENGTH + 1];
        // Step 1: Decode magic string
        if (decode_magic_string(magic_string, decInfo) == e_success)
        {
            printf("Decoded magic string successfully\n");
            // Step 2: Decode secret file extension size
            if (decode_secret_file_extn_size(decInfo) == e_success)
            {
                printf("Decoded secret file extn size successfully\n");
                // Step 3: Decode secret file extension
                if (decode_secret_file_extn(decInfo->extn_secret_file, decInfo) == e_success)
                {
                    printf("Decode secret file extn successfully\n");
                    printf("%s\n", decInfo->extn_secret_file);
                    // Step 4: Decode secret file size
                    if (decode_secret_file_size(decInfo) == e_success)
                    {
                        printf("Decoded secret file size successfully\n");
                        // Step 5: Decode secret data into memory
                        if (decode_secret_data(decInfo) == e_success)
                        {
                            printf("Decoded secret data successfully\n");
                            // Step 6: Open output file
                            decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
                            if (decInfo->fptr_output == NULL)
                            {
                                perror("fopen");
                                fprintf(stderr, "ERROR: Unable to create output file %s\n", decInfo->output_fname);
                                return e_failure;
                            }
                            // Step 7: Write decoded data to file
                            if (write_decoded_data_to_file(decInfo) == e_success)
                            {
                                printf("Write secret data in output text file successfully\n");
                                fclose(decInfo->fptr_output);
                                decInfo->fptr_output = NULL;
                              //  printf("Info :Decoding is success\n");
                                return e_success;
                            }
                            else
                            {
                                printf("Failed to write secret data in output text file\n");
                                fclose(decInfo->fptr_output);
                                return e_failure;
                            }
                        }
                        else
                        {
                            printf("Failed to decode secret data\n");
                            return e_failure;
                        }
                    }
                    else
                    {
                        printf("Failed to decode secret file size\n");
                        return e_failure;
                    }
                }
                else
                {
                    printf("Failed to decode secret file extn\n");
                    return e_failure;
                }
            }
            else
            {
                printf("Failed to decode secret file extn size\n");
                return e_failure;
            }
        }
        else
        {
            printf("Failed to decode magic string\n");
            return e_failure;
        }
    }
    else
    {
        printf("Failed to open files\n");
        return e_failure;
    }
    return e_failure; // fallback safety
}