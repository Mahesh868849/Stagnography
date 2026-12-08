#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "decode.h"
#include "common.h"
#include <string.h>


/* Read and validate decode arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // Validate source image extension
    if (argv[2] == NULL)
    {
        printf("ERROR: Source file not provided.\n");
        return e_failure;
    }
    char *p = strrchr(argv[2], '.');
    if (p == NULL || strcmp(p, ".bmp") != 0)
    {
        printf("ERROR: Invalid source file extension.\n");
        return e_failure;
    }
    decInfo->stego_image_fname = argv[2];
    // Validate output file extension
    if (argv[3] == NULL)
    {
        decInfo->decode_image_fname = "Decode.txt";
    }
    else
    {
        p = strrchr(argv[3], '.');
        if (p == NULL || strcmp(p, ".txt") != 0)
        {
            printf("ERROR: Invalid output file extension.\n");
            return e_failure;
        }
        decInfo->decode_image_fname = argv[3];
    }
    return e_success;
}

Status open_files2(DecodeInfo *decInfo)
{
    //Stego img file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    // Do Error handling
    if (decInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
    	return e_failure;
    }
    return e_success;
}

Status decode_magic_string(DecodeInfo *decInfo)
{
    fseek(decInfo->fptr_stego_image,54,SEEK_SET);

    char str[3];
    size_t i=0;
    while(i<strlen(MAGIC_STRING))
    {
        char buffer[8];
        if(fread(buffer, sizeof(char), 8, decInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
        decode_byte_from_lsb(&str[i], buffer);
        i++;
    }
    str[i] = '\0';
    if(strcmp(str,MAGIC_STRING) != 0)
    return e_failure;
    return e_success;
}

Status decode_secret_file_extn_size(int *size, DecodeInfo *decInfo)
{
    char buffer[32];
    if(fread(buffer, sizeof(char), 32, decInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }
    decode_size_from_lsb(size, buffer);

    // extn_decode_file holds 4 chars + '\0'
    if(*size < 0 || *size > 4){
        printf("Invalid extension size in image\n");
        return e_failure;
    }
    return e_success;
}


Status decode_secret_file_extn(char *file_extn, DecodeInfo *decInfo)
{
    char buffer[8];
    for(int i=0; i<decInfo->extn_size; i++)
    {
        if(fread(buffer, sizeof(char), 8, decInfo->fptr_stego_image) != 8)
        {
            printf("Failed to read extension\n");
            return e_failure;
        }
        decode_byte_from_lsb(&file_extn[i], buffer);
    }
    file_extn[decInfo->extn_size] = '\0';
    return e_success;
}


Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo)
{
    char buffer[32];
    int size=0;
    if(fread(buffer, sizeof(char), 32, decInfo->fptr_stego_image) != 32)
    {
        printf("ERROR: Failed to read secret file size from stego image.\n");
        return e_failure;
    }
    decode_size_from_lsb(&size, buffer);
    if(size < 0)
    {
        printf("ERROR: Invalid secret file size in image.\n");
        return e_failure;
    }
    *file_size = size;
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char data;
    
    decInfo->fptr_decode_image = fopen(decInfo->decode_image_fname, "wb");
    if(decInfo->fptr_decode_image == NULL)
    {
        printf("Unable to open output file\n");
        return e_failure;
    }
    
    for(int i = 0; i < decInfo->size_secret_file; i++)
    {
        if(fread(buffer, sizeof(char), 8, decInfo->fptr_stego_image) != 8)
        {
            fclose(decInfo->fptr_decode_image);
            printf("ERROR: Failed to read secret data from stego image.\n");
            return e_failure;
        }
        
        if(decode_byte_from_lsb(&data, buffer) == e_failure)
        {
            printf("ERROR: Failed to decode secret data.\n");
            fclose(decInfo->fptr_decode_image);
            return e_failure;
        }
        // Step 4 -> Write decoded byte into output file
        if(fwrite(&data, sizeof(char), 1, decInfo->fptr_decode_image) != 1)
        {
            printf("ERROR: Failed to write decoded data into output file.\n");
            fclose(decInfo->fptr_decode_image);
            return e_failure;
        }
    }
    fclose(decInfo->fptr_decode_image);
    return e_success;
}


Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    *data = 0;
    int i=7;
    while(i>=0)
    {
        char bit = image_buffer[i] & 1;
        *data = *data | (bit << i);
        i--;
    }
    return e_success;
}


Status decode_size_from_lsb(int *size, char *image_buffer)
{
    *size = 0;
    int i=31;
    while(i>=0)
    {
        int bit = image_buffer[i] & 1;
        *size = *size | (bit << i);
        i--;
    }
    return e_success;
}


Status do_decoding(DecodeInfo *decInfo)
{
    if(open_files2(decInfo) == e_failure)
    {
        printf("Unable to open the stego image\n");
        return e_failure;
    }
    printf("Stego image opened successfully\n");

    if(decode_magic_string(decInfo) == e_failure)
    {
        printf("Decoding MAGIC STRING failed\n");
        return e_failure;
    }
    printf("MAGIC STRING decoded successfully\n");

    if(decode_secret_file_extn_size(&decInfo->extn_size, decInfo) == e_failure)
    {
        printf("Decoding secret file extension size failed\n");
        return e_failure;
    }
    printf("Secret file extension size decoded successfully\n");

    if(decode_secret_file_extn(decInfo->extn_secret_file, decInfo) == e_failure)
    {
        printf("Decoding secret file extension failed\n");
        return e_failure;
    }
    printf("Secret file extension decoded successfully\n");


    if(decode_secret_file_size(&decInfo->size_secret_file, decInfo) == e_failure)
    {
        printf("Decoding secret file size failed\n");
        return e_failure;
    }
    printf("Secret file size decoded successfully\n");


    if(decode_secret_file_data(decInfo) == e_failure)
    {
        printf("Decoding secret file data failed\n");
        return e_failure;
    }
    printf("Secret file data decoded successfully\n");

    return e_success;
}