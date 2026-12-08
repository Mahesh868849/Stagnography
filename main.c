/*Name : Thoorpinti Mahesh babu
 Title : Steganography
 Descripition : **LSB Image Steganography:** A simple security project that hides
  secret messages inside an image by modifying the Least Significant Bits (LSB) of pixel
   values, allowing secure communication without visibly changing the image.
Batch id : 26018f 
*/

#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *);

int main(int argc, char *argv[]) // .aout -e <source_file> <secret_data_file> <optional>
{ 
    if(argc < 2)
    {
        printf("ERROR : provide minimum arguments\n");
        return e_failure;
    }
    OperationType operationType = check_operation_type(argv[1]);
    if(operationType == e_encode)
    {
        if(argc < 4 || argc > 5)
        {
            printf("Usage: ./a.out -e source.bmp secret.txt [output.bmp]\n");
            return e_failure;
        }

        EncodeInfo encInfo;
        if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
        {
            printf("ERROR : Argument validation is failed\n");
            return e_failure;
        }
        printf("Validation done successfully\n");

        if(do_encoding(&encInfo) == e_failure)
        {
            printf("Encoding is failed\n");
            return e_failure;
        }
        printf("Encoding done successfully\n");
    }
    else if(operationType == e_decode)
    {
        if(argc < 3 || argc > 4)
        {
            printf("Usage: ./a.out -d stego.bmp [output_filename]\n");
            return e_failure;
        }
        DecodeInfo decInfo;
        if(read_and_validate_decode_args(argv, &decInfo) == e_failure)
        {
            printf("ERROR: Decode argument validation failed\n");
            return e_failure;
        }
        printf("Decode validation completed successfully\n");
        
        if(do_decoding(&decInfo) == e_failure)
        {
            printf("Decoding failed\n");
            return e_failure;
        }
        printf("Decoding completed successfully\n");
    }
    else{
        printf("ERROR : Unsupported operation\n");
        return e_failure;
    }
    return e_success;
}

OperationType check_operation_type(char *symbol)
{
    if(strcmp(symbol, "-e") == 0)
    {
        return e_encode;
    }
    if(strcmp(symbol, "-d") == 0)
    {
        return e_decode;
    }
    return e_unsupported;
}
