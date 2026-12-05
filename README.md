# Image Steganography in C

A small command line tool that hides a text message inside a BMP image, and brings it back out again. I made it in C to practice working with bits, binary files, structures, pointers, and splitting a program into several `.c` and `.h` files.

The hidden message cannot be seen. The picture looks exactly the same, because only the very last bit of some image bytes is changed. You need the secret "magic string" to get the message back.

## What you can do

| Command | What it does |
|---|---|
| `./a.out -e sample.bmp secret.txt stego.bmp` | Hide `secret.txt` inside `sample.bmp` and save the result as `stego.bmp` |
| `./a.out -e sample.bmp secret.txt` | Same, and the output is named `stego.bmp` |
| `./a.out -d stego.bmp` | Get the hidden message back, saved as `output.txt` |

Both modes ask you for a magic string. You must type the same one to decode.

## Example

```
$ ./a.out -e sample.bmp secret.txt stego.bmp
you chose encoding
read and validate is successful
width = 640
height = 480
enter the magic string: key123
header completed successfully
encoded magic string size completed
encoded magic string completed
encoded secret_file_extn_size completed
encoded secret_file_extn completed
encoded secret_file_data_size completed
encoded secret_file_data completed
Encoding completed successfully

$ ./a.out -d stego.bmp
you chose decoding
read and validate is successful
successfully opened file
Enter the magic string: key123
Magic string matched successfully
Secret file extension : .txt
Secret file size : 30
Hello from the hidden message!
Decoded file successfully stored as output.txt
Decoding completed successfully
```

A wrong magic string stops the decoding with `Magic string is not matching`.

## How to run

You need `gcc` installed.

```bash
git clone https://github.com/<your-username>/<repo-name>.git
cd <repo-name>
gcc main.c encode.c decode.c -o a.out
./a.out -e sample.bmp secret.txt stego.bmp
./a.out -d stego.bmp
```

The repo has a small `sample.bmp` and a `secret.txt` so you can try it straight away.

## How this project works, in simple points

1. A picture is a long list of bytes. Each byte is a number from 0 to 255 that sets how much red, green or blue a dot has.
2. Changing only the **last bit** of a byte changes that number by at most 1. Nobody can see that difference.
3. Every character of your message is 8 bits, so it is hidden in the last bits of **8 image bytes**, one bit per byte.
4. The program copies the BMP header, then hides the magic string, the file extension, the message size and the message itself, one after the other.
5. It then copies the rest of the image without changing it.
6. To decode, the program reads the last bit of the same bytes in the same order, puts the bits back together, and writes the message to a file.
7. If the magic string you type does not match the one stored in the image, nothing is decoded.

## What is stored in the image

Everything is stored one after the other, starting right after the 54 byte BMP header:

| Part | Image bytes used |
|---|---|
| Size of the magic string | 32 |
| The magic string | 8 for every character |
| Size of the file extension | 32 |
| The file extension (`.txt`) | 8 for every character |
| Size of the secret message | 32 |
| The secret message | 8 for every character |

So the image needs at least `(16 + magic string length + message length) × 8` bytes. In the example above, a 6 character magic string and a 30 byte message need only 416 bytes of the 921,654 bytes in `sample.bmp`. Only 156 of those bytes actually change, because many last bits already match.

## How it works

**Encoding (`-e`)**
1. Check the file names and open the image, the secret file and the output image.
2. Check that the image is a 24 bit BMP and that the message fits.
3. Ask for the magic string.
4. Copy the 54 byte header.
5. Hide the magic string size, the magic string, the extension size, the extension, the message size and the message.
6. Copy the rest of the image.

**Decoding (`-d`)**
1. Open the image and check that it is a 24 bit BMP.
2. Ask for the magic string.
3. Read the hidden magic string size and the magic string, and compare them with what you typed.
4. Read the extension size and the extension, then the message size.
5. Read the message and save it as `output` plus the extension.

## What it checks

- The image must end with `.bmp`, the secret file with `.txt`, and the output image must be a different file from the source
- The image must be a 24 bit BMP with a 54 byte header, so a JPEG renamed to `.bmp` is refused
- The secret file can be at most 100 bytes and must be plain text
- The message must fit inside the image
- The magic string can be at most 19 characters
- When decoding, the hidden sizes are checked before they are used, so a wrong or damaged image cannot crash the program
- If encoding fails, no half written image is left behind

## Files in this project

- `main.c` reads the command line and calls encode or decode
- `encode.c` and `encode.h` hide a message in an image
- `decode.c` and `decode.h` get the message back
- `types.h` has the shared types, `Status` and `OperationType`
- `sample.bmp` and `secret.txt` are small files to try it with

## What I learned

- Working with single bits using shifts and masks
- Reading and writing binary files with `fopen`, `fread`, `fwrite` and `fseek`
- How a BMP file is laid out
- Passing structures by pointer between files
- Checking every input, so bad data cannot crash the program
- Cleaning up files and memory when something fails

## Limits and what I want to improve

- Only 24 bit BMP images work. A JPEG or PNG would lose the hidden bits when saved, so convert only to BMP
- Only `.txt` messages up to 100 bytes. Raising `MAX_SECRET_BUF_SIZE` is the first step to hide more
- The magic string is a simple check and not encryption. It is stored in the image itself, so this is for learning, not for real secrets
- Decoding always writes `output.txt`, so it replaces an existing file with that name
- Hide any file type, not only text
- Encrypt the message before hiding it
- Add a Makefile
