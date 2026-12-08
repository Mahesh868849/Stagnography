#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18, 
 * and height after that. size is 4 bytes
 */

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    
    return ftell(fptr);
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    //To validate source file Extension.   
    if(!strstr(argv[2], ".bmp")){
        printf("Invalid Source file extension.\n");
        return e_failure;
    }
    encInfo->src_image_fname = argv[2];

    //To validate secret file Extension.
    if(!strstr(argv[3], ".txt") != 0){
        printf("Invalid Secret file extension.\n");
        return e_failure;
    }
    encInfo ->secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file,".txt");

    //To validate Output file Extension.
    if( argv[4] == NULL){
        encInfo->stego_image_fname = "Stego.bmp";
    }
    else{
        if(!strstr(argv[4], ".bmp") != 0){
            printf("Invalid Output File Extension.\n");
            return e_failure;
        }
        encInfo->stego_image_fname = argv[4];
    }
    return e_success;

}

Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    // Magic                 = 2 × 8 = 16
    // Extension size        = 4 × 8 = 32
    // Extension             = 4 × 8 = 32
    // Secret size           = 4 × 8 = 32
    // Secret data           = 9 × 8 = 72

    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    if(encInfo->size_secret_file > sizeof(encInfo->secret_data))
    {
        printf("Secret file is too large\n");
        return e_failure;
    }
    uint size = (16+32 + (strlen(encInfo->extn_secret_file) * 8) + 32 + (encInfo->size_secret_file * 8));
    if(encInfo->image_capacity >= size)
    {
        return e_success;
    }
    else
    {
        printf("Source File has not Enough Space to do Encoding\n");
        return e_failure;
    }   
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    rewind(fptr_src_image);
    char buffer[54];
    if(fread(buffer, sizeof(char), 54, fptr_src_image) != 54)
    {
        printf("ERROR: Failed to read BMP header from source image.\n");
        return e_failure;
    }
    if(fwrite(buffer, sizeof(char), 54, fptr_dest_image) != 54)
    {
        printf("ERROR: Failed to write BMP header into destination image.\n");
        return e_failure;
    }
    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8];

    for(size_t i = 0; i < strlen(magic_string); i++){
        fread(&buffer, sizeof(char), 8, encInfo ->fptr_src_image);

        encode_byte_to_lsb(magic_string[i], buffer);

        fwrite(buffer, sizeof(char), 8, encInfo->fptr_stego_image);
    }
    return e_success;
}

Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32];

    fread(&buffer, sizeof(char), 32, encInfo ->fptr_src_image);

    encode_size_to_lsb(size, buffer);

    fwrite(buffer, sizeof(char), 32, encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char buffer[8];
    for(size_t i = 0; i < strlen(file_extn); i++)
    {
        fread(&buffer, sizeof(char), 8, encInfo->fptr_src_image);

        encode_byte_to_lsb(file_extn[i], buffer);

        fwrite(buffer, sizeof(char), 8, encInfo->fptr_stego_image);
    } 
    return e_success;   
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];

    fread(&buffer, sizeof(char), 32, encInfo ->fptr_src_image);

    encode_size_to_lsb(file_size, buffer);

    fwrite(buffer, sizeof(char), 32, encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[8];
    rewind(encInfo->fptr_secret);
    for(long i = 0; i < encInfo->size_secret_file; i++){
        fread(&buffer, sizeof(char), 8, encInfo ->fptr_src_image);

        int ch = getc(encInfo->fptr_secret);
        encode_byte_to_lsb(ch, buffer);

        fwrite(buffer, sizeof(char), 8, encInfo->fptr_stego_image);
    }
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, 1, 1, fptr_src) == 1)   // Read remaining bytes
    {
        fwrite(&ch, 1, 1, fptr_dest);       // Write to destination
    }

    if(ftell(fptr_src) == ftell(fptr_dest))  // Check if both pointers match
    {
        return e_success;
    }
    return e_failure;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for(int i=0; i<8; i++)
    {
        char bit = (data & 1);
        image_buffer[i] = image_buffer[i] & (~(1<<0));
        image_buffer[i] = image_buffer[i] | bit;
        data = data >> 1;
    }
    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    for(int i=0; i<32; i++)
    {
        int bit = size & 1;
        imageBuffer[i] = imageBuffer[i] & (~(1<<0));
        imageBuffer[i] = imageBuffer[i] | bit;
        size = size >> 1;
    }
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    if(open_files(encInfo) == e_failure)
    {
        printf("Unable to open the files\n");
        return e_failure;
    }
    printf("Files opened successfully\n");            

    if(check_capacity(encInfo) == e_failure)
    {
        printf("Insufficient image capacity\n");
        return e_failure;
    }       
    printf("Sufficient image capacity\n");

    if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("Failed to copy the bmp header\n");
        return e_failure;
    }
    printf("Bmp header is copied successfully\n");
    if(encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
    {
        printf("Encoding the MAGIC STRING is failed\n");
        return e_failure;
    }
    printf("MAGIC STRING is encoded successfully\n");
    if(encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo) == e_failure)
    {
        printf("Encoding the secret file extension size is failed\n");
        return e_failure;
    }
    printf("Secret file extension size is encoded successfully\n");
    if(encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_failure)
    {
        printf("Encoding secret file extension is failed\n");
        return e_failure;
    }
    printf("Secret file extension is encoded successfully\n");
    if(encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure)
    {
        printf("Encoding secret file size is failed\n");
        return e_failure;
    }
    printf("Secret file size is encoded successfully\n");
    if(encode_secret_file_data(encInfo) == e_failure)
    {
        printf("Encoding secret file data is failed\n");
        return e_failure;
    }
    printf("Secret file data is encoded successfully\n");
    if(copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("Failed to copy remaining image data\n");
        return e_failure;
    }
    printf("Remaining image data is copied successfully\n");
    
    return e_success;
}