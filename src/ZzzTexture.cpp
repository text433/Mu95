// ZzzTexture.cpp - texture loading and release. Module from 0x00523C20 (at least) to the libjpeg
// of the 0.97d binary. Why ZzzTexture: in 5.2 SaveImage, OpenJpegBuffer, the
// JPEG/TGA loader (here LoadTextureJpg 0x00524360 and LoadTextureTga 0x005247F0, immediate neighbors) and the
// release (DeleteBitmap) are in ZzzTexture.cpp; right after comes libjpeg (0x00524D30 onward).
//
// Ported in this file:
//   0x00523C20  WriteJpeg      (name from 5.2 and Ghidra)
//   0x00523D50  SaveImage      (name from 5.2 and Ghidra)
//   0x00523F80  OpenJpegBuffer (name from 5.2 and Ghidra)
//   0x00524340  my_error_exit  (name from 5.2 and the libjpeg example; FUN_ in Ghidra)
//   0x00524360  LoadTextureJpg (LoadBitmap / OpenJpegBuffer in 5.2; Ghidra name)
//   0x005247F0  LoadTextureTga (LoadBitmapAlpha / OpenTga in 5.2; Ghidra name)
//   0x00524C70  ReleaseTexture (DeleteBitmap in 5.2; Ghidra name)
//
// SaveImage: strings "Data2\" 0x005557B0, "Data\" 0x005557A8, "rb" 0x005530AC, "wb" 0x00554818;
// '.' (0x2E) separates the extension. OpenJpegBuffer: 1/255 = 0x3B808081 (0x0054DB64, float), multiplied
// (not divided); 24 (0x18) = .OZJ header; 3 floats per pixel (assumes RGB, as 5.2 does).
//
// Globals: Bitmaps 0x088A6FC0 (step 0x38), TotalTextureMemory 0x088BACF0, UseDataOrData2Folder
// 0x005557D0, g_ErrorReport 0x055C4C48, g_hWnd 0x055C5054.
//
// .rdata strings: 0x005557B0 "Data2\", 0x005557A8 "Data\", 0x0055CA5C "OZJ", 0x0055CA94 "OZT",
// 0x005530AC "rb", 0x0055CA7C "%s - File not exist..", 0x00553094 "%s - File not exist.",
// 0x0055CA60 "%s of %s - File not exist.", 0x00553128 "\r\n".
//
// Constants: 24 (0x18) = .OZJ header before the JPEG; 4 = .OZT header before the TGA (the
// TGA header has the width at +12, the height at +14, the bits per pixel at +16 and the pixels at
// +18); 256 = largest accepted side and cap of the power of 2; 3 / 4 = components (RGB / RGBA); 62 /
// 0x1D0 = JPEG_LIB_VERSION / sizeof(struct jpeg_decompress_struct) of libjpeg 6b (the
// jpeg_create_decompress).
//
// libjpeg: the 6b, from the toolchain (lib\libjpeg; the binary's jpeg_* functions, from 0x00524D30 onward,
// are not ported).
//
// Names: Ghidra and 5.2. Body: 0.97d binary.

#include "stdafx.h"
#include <setjmp.h>
#include "Utilities/Log/ErrorReport.h"

// jmorecfg.h: XMD_H avoids the typedef long INT32 (Windows' basetsd.h already has INT32, as int), and
// its empty FAR would replace Windows' (`far`, also empty).
#define XMD_H
#undef FAR
extern "C"
{
#include "jpeglib.h"
}
#undef FAR
#define FAR far

// libjpeg's error_exit returns control to the setjmp of LoadTextureJpg (jerr.pub at [EBP-0x4A8],
// setjmp_buffer right after, at +0x84 = sizeof(struct jpeg_error_mgr)).
struct my_error_mgr
{
    struct jpeg_error_mgr pub;
    jmp_buf setjmp_buffer;
};

typedef struct my_error_mgr* my_error_ptr;

METHODDEF(void) my_error_exit(j_common_ptr cinfo);

// @ 0x00523C20 - writes Buffer (RGB, rows bottom to top, as it comes out of glReadPixels) to filename
// as a JPEG of quality quality. Only caller: SaveScreen (0x0050C09A), which does not read the return.
//
// ORIGINAL BEHAVIOR, preserved:
//   - if fopen fails, it returns FALSE without jpeg_destroy_compress (the created object leaks);
//   - row_pointer uses the ARGUMENT's Height; row_stride and the loop limit use cinfo.image_width /
//     cinfo.image_height (re-read from the struct), as in 5.2. Unsigned comparison (JDIMENSION).
// The original calls jpeg_CreateCompress(&cinfo, 62, 0x178) (libjpeg 6b): here the toolchain's libjpeg
// macro, which passes its version and size.
bool WriteJpeg(char* filename, int Width, int Height, unsigned char* Buffer, int quality)
{
    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;
    FILE* outfile;
    JSAMPROW row_pointer[1];
    int row_stride;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);

    if ((outfile = fopen(filename, "wb")) == NULL)
    {
        return FALSE;
    }
    jpeg_stdio_dest(&cinfo, outfile);

    cinfo.image_width = Width;
    cinfo.image_height = Height;
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, quality, TRUE);
    jpeg_start_compress(&cinfo, TRUE);
    row_stride = cinfo.image_width * 3;

    while (cinfo.next_scanline < cinfo.image_height)
    {
        row_pointer[0] = &Buffer[(Height - cinfo.next_scanline - 1) * row_stride];
        jpeg_write_scanlines(&cinfo, row_pointer, 1);
    }

    jpeg_finish_compress(&cinfo);
    fclose(outfile);
    jpeg_destroy_compress(&cinfo);
    return TRUE;
}

// @ 0x00523D50 - editor mode: copies Data2\<filename> to Data\<filename up to the dot><Ext>, with
// HeaderSize header bytes in front (copied from the start of the file itself). Without PakBuffer or
// without Size it reads the Data2 file (and Size becomes its size).
//
// ORIGINAL BEHAVIOR, preserved:
//   - the name up to the dot is copied with the dot; with no dot, the 0 goes to NewFileName[len + 1] and
//     NewFileName[len] keeps what was in the frame. In the original the name read from Data2 and the new
//     name occupy the SAME space ([ESP+0x2C]): the port uses a single buffer for both, and that byte
//     comes from "Data2\..." when the read branch ran (deviation of letter in service of fidelity);
//   - memcpy of HeaderSize bytes into Header[24], unbounded (the callers pass 24 or 4);
//   - the final test uses PakBuffer / Size already swapped by the read branch: the buffer read is only freed
//     if the file had 0 bytes (it leaks otherwise), and never if the write fopen fails.
void SaveImage(int HeaderSize, char* Ext, char* filename, BYTE* PakBuffer, int Size)
{
    char NewFileName[256];      // also the 5.2's OpenFileName (same slot in the original)
    char SaveFileName[256];
    char Header[24];

    if (PakBuffer == NULL || Size == 0)
    {
        strcpy(NewFileName, "Data2\\");
        strcat(NewFileName, filename);
        FILE* fp = fopen(NewFileName, "rb");
        if (fp == NULL)
        {
            return;
        }
        fseek(fp, 0, SEEK_END);
        Size = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        // The original calls operator new (0x0053D1AE) and operator delete (0x0053D08C).
        PakBuffer = new BYTE[Size];
        fread(PakBuffer, 1, Size, fp);
        fclose(fp);
    }

    memcpy(Header, PakBuffer, HeaderSize);

    // strlen recomputed on every iteration, as in the binary.
    int i;
    for (i = 0; i < (int)strlen(filename); i++)
    {
        NewFileName[i] = filename[i];
        if (filename[i] == '.')
        {
            break;
        }
    }
    NewFileName[i + 1] = 0;
    strcat(NewFileName, Ext);

    strcpy(SaveFileName, "Data\\");
    strcat(SaveFileName, NewFileName);
    FILE* fp = fopen(SaveFileName, "wb");
    if (fp == NULL)
    {
        return;
    }
    fwrite(Header, 1, HeaderSize, fp);
    fwrite(PakBuffer, 1, Size, fp);
    fclose(fp);

    if (PakBuffer == NULL || Size == 0)
    {
        delete[] PakBuffer;
    }
}

// @ 0x00523F80 - reads an .OZJ (JPEG with a 24-byte header) into BufferFloat, 3 RGB floats in [0, 1]
// per pixel, with the image flipped vertically (the 1st line of the JPEG goes to the end). With
// UseDataOrData2Folder (the normal case) it reads Data\<filename up to the dot>OZJ skipping the header; with 0
// (editor mode) it reads Data2\<filename> from the start and calls SaveImage (which generates the .OZJ). Missing file:
// writes the error to the log, shows the MessageBox, sends WM_DESTROY and returns false.
//
// Different from 5.2: the editor mode branch (5.2 does not have it) and the conversion by multiplying by
// the float 1/255 (0x3B808081), not dividing by 255.
//
// ORIGINAL BEHAVIOR, preserved: the same name cut up to the dot as LoadTextureJpg (with no
// dot, the byte before the final 0 is left unwritten); the message goes as a FORMAT to
// g_ErrorReport.Write; the float loop steps by 3 without looking at output_components.
bool OpenJpegBuffer(char* filename, float* BufferFloat)
{
    char FileName[256];
    char Text[256];
    char NewFileName[256];

    if (UseDataOrData2Folder == 0)
    {
        strcpy(FileName, "Data2\\");
        strcat(FileName, filename);
    }
    else
    {
        // strlen recomputed on every iteration, as in the binary.
        int i;
        for (i = 0; i < (int)strlen(filename); i++)
        {
            NewFileName[i] = filename[i];
            if (filename[i] == '.')
            {
                break;
            }
        }
        NewFileName[i + 1] = 0;

        strcpy(FileName, "Data\\");
        strcat(FileName, NewFileName);
        strcat(FileName, "OZJ");
    }

    FILE* infile = fopen(FileName, "rb");
    if (infile == NULL)
    {
        sprintf(Text, "%s - File not exist.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write("\r\n");
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return false;
    }

    // UseDataOrData2Folder is re-read here (0x0052412F).
    if (UseDataOrData2Folder == 0)
    {
        SaveImage(24, "OZJ", filename, NULL, 0);
    }
    else
    {
        fseek(infile, 24, SEEK_SET);
    }

    struct jpeg_decompress_struct cinfo;
    struct my_error_mgr jerr;

    cinfo.err = jpeg_std_error(&jerr.pub);
    jerr.pub.error_exit = my_error_exit;
    if (setjmp(jerr.setjmp_buffer))
    {
        jpeg_destroy_decompress(&cinfo);
        fclose(infile);
        return false;
    }

    jpeg_create_decompress(&cinfo);
    jpeg_stdio_src(&cinfo, infile);
    jpeg_read_header(&cinfo, TRUE);
    jpeg_start_decompress(&cinfo);

    int row_stride = cinfo.output_width * cinfo.output_components;
    JSAMPARRAY buffer = (*cinfo.mem->alloc_sarray)((j_common_ptr)&cinfo, JPOOL_IMAGE, row_stride, 1);

    // The original calls operator new (0x0053D1AE) and operator delete (0x0053D08C).
    BYTE* Buffer = new BYTE[cinfo.output_height * cinfo.output_components * cinfo.output_width];

    // The line read (output_scanline already incremented) goes to line height - scanline: flipped.
    while (cinfo.output_scanline < cinfo.output_height)
    {
        jpeg_read_scanlines(&cinfo, buffer, 1);
        memcpy(Buffer + (cinfo.output_height - cinfo.output_scanline) * row_stride, buffer[0], row_stride);
    }

    // FILD of the byte (exact) * float 1/255 (0x3B808081), FSTP float: a single rounding, at the destination
    // (the product of 8 by 24 bits is exact in the register; the result is the same on any path).
    int Index = 0;
    for (JDIMENSION y = 0; y < cinfo.output_height; y++)
    {
        for (JDIMENSION x = 0; x < cinfo.output_width; x++)
        {
            BufferFloat[Index    ] = (float)Buffer[Index    ] * (1.f / 255.f);
            BufferFloat[Index + 1] = (float)Buffer[Index + 1] * (1.f / 255.f);
            BufferFloat[Index + 2] = (float)Buffer[Index + 2] * (1.f / 255.f);
            Index += 3;
        }
    }
    delete[] Buffer;

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    fclose(infile);

    return true;
}

// @ 0x00524340 - libjpeg fatal error: writes the message (output_message) and returns to the setjmp.
METHODDEF(void) my_error_exit(j_common_ptr cinfo)
{
    my_error_ptr myerr = (my_error_ptr)cinfo->err;
    (*cinfo->err->output_message)(cinfo);
    longjmp(myerr->setjmp_buffer, 1);
}

// @ 0x00524360 - loads the JPEG into texture Index. With UseDataOrData2Folder (the normal case) it reads
// Data\<FileName up to the dot>OZJ skipping the 24 header bytes; with 0 (editor mode) it reads
// Data2\<FileName> from the start and calls SaveImage (which generates the .OZJ). Missing file: false, and with
// Check it still writes the error to the log, shows the MessageBox and sends WM_DESTROY (closes the game).
//
// An image with a side larger than 256 does not become a texture, and the texture that was in Index is not released. The
// sides go up to the next power of 2 (at most 256); the image stays in the corner, and the rest of the
// buffer is not zeroed (new, uninitialized).
//
// ORIGINAL BEHAVIOR, preserved:
//   - the name up to the dot is copied with the dot; with no dot in the name, the byte before the final 0 stays
//     unwritten (stack junk - in VS2022 Debug, 0xCC), and with an empty name the first one;
//   - the error message goes to g_ErrorReport.Write as a FORMAT (a % in the path ruins it);
//   - image larger than 256: jpeg_finish_decompress is called without reading the lines; libjpeg reports
//     an error (JERR_TOO_LITTLE_DATA), my_error_exit returns to the setjmp and the function returns false;
//   - Ref goes up without checking whether the slot already had a texture: ReleaseTexture only drops one reference.
bool LoadTextureJpg(char* FileName, int Index, int Filter, int Wrap, char* ModelName, bool Check)
{
    char FileName2[256];
    char Text[256];
    char NewFileName[256];

    if (UseDataOrData2Folder == 0)
    {
        strcpy(FileName2, "Data2\\");
        strcat(FileName2, FileName);
    }
    else
    {
        // strlen recomputed on every iteration, as in the binary.
        int i;
        for (i = 0; i < (int)strlen(FileName); i++)
        {
            NewFileName[i] = FileName[i];
            if (FileName[i] == '.')
            {
                break;
            }
        }
        NewFileName[i + 1] = NULL;

        strcpy(FileName2, "Data\\");
        strcat(FileName2, NewFileName);
        strcat(FileName2, "OZJ");
    }

    FILE* fp = fopen(FileName2, "rb");
    if (fp == NULL)
    {
        if (Check)
        {
            if (ModelName == NULL)
            {
                sprintf(Text, "%s - File not exist..", FileName2);
            }
            else
            {
                sprintf(Text, "%s of %s - File not exist.", FileName2, ModelName);
            }
            g_ErrorReport.Write(Text);
            g_ErrorReport.Write("\r\n");
            MessageBox(g_hWnd, Text, NULL, MB_OK);
            SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        }
        return false;
    }

    if (UseDataOrData2Folder == 0)
    {
        SaveImage(24, "OZJ", FileName, NULL, 0);
    }
    else
    {
        fseek(fp, 24, SEEK_SET);
    }

    struct jpeg_decompress_struct cinfo;
    struct my_error_mgr jerr;

    cinfo.err = jpeg_std_error(&jerr.pub);
    jerr.pub.error_exit = my_error_exit;
    if (setjmp(jerr.setjmp_buffer))
    {
        jpeg_destroy_decompress(&cinfo);
        fclose(fp);
        return false;
    }

    jpeg_create_decompress(&cinfo);
    jpeg_stdio_src(&cinfo, fp);
    jpeg_read_header(&cinfo, TRUE);
    jpeg_start_decompress(&cinfo);

    // Comparisons: side > 256 unsigned (JA); the power-of-2 ones, signed (JGE / JL).
    if (cinfo.output_width <= 256 && cinfo.output_height <= 256)
    {
        int Width;
        int Height;
        for (Width = 1; Width < (int)cinfo.output_width && Width < 256; Width <<= 1);
        for (Height = 1; Height < (int)cinfo.output_height && Height < 256; Height <<= 1);

        BITMAP_t* b = &Bitmaps[Index];
        ReleaseTexture(Index);

        b->Components = 3;
        b->Width = (float)Width;
        b->Height = (float)Height;
        // The original calls operator new (0x0053D1AE); ReleaseTexture frees with delete[].
        b->Buffer = new BYTE[Width * Height * 3];
        // DEVIATION OF LETTER in service of fidelity: the original does NOT zero the buffer, and whatever the image
        // does not cover (it is copied line by line, only up to output_width x output_height) keeps
        // what the heap had. In VC6 release that is memory freshly handed over by the system, normally
        // zeroed: the remainder comes out black. The VS2022 Debug heap fills with 0xCD and the remainder shows up
        // as a light gray strip (seen at run time: the intro logo has 193 lines, the scene
        // draws 195, and the last two came out as a white line). Zeroing reproduces the original's
        // result.
        memset(b->Buffer, 0, Width * Height * 3);
        TotalTextureMemory += b->Components * Height * Width;

        int row_stride = cinfo.output_width * cinfo.output_components;
        JSAMPARRAY buffer = (*cinfo.mem->alloc_sarray)((j_common_ptr)&cinfo, JPOOL_IMAGE, row_stride, 1);

        // The line read goes to line (output_scanline - 1) of the buffer, of width Width * 3.
        while (cinfo.output_scanline < cinfo.output_height)
        {
            jpeg_read_scanlines(&cinfo, buffer, 1);
            memcpy(b->Buffer + (cinfo.output_scanline - 1) * Width * 3, buffer[0], row_stride);
        }

        b->Ref++;
        glGenTextures(1, &b->TextureNumber);
        glBindTexture(GL_TEXTURE_2D, b->TextureNumber);
        glTexImage2D(GL_TEXTURE_2D, 0, 3, Width, Height, 0, GL_RGB, GL_UNSIGNED_BYTE, b->Buffer);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, Filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, Filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, Wrap);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, Wrap);
    }

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    fclose(fp);

    return true;
}

// @ 0x005247F0 - loads the 32-bit TGA into texture Index (LoadBitmapAlpha / OpenTga of 5.2;
// Ghidra name). With UseDataOrData2Folder (the normal case) it reads Data\<FileName up to the dot>OZT, where the
// TGA header starts 4 bytes later (width at +16); with 0 (editor mode) it reads Data2\<FileName>
// (the raw .tga, width at +12) and calls SaveImage with the whole file (generates the .OZT). Missing
// file: false, and with Check it still writes the error to the log, shows the MessageBox and sends WM_DESTROY.
//
// An image that is not 32-bit or has a side larger than 256 (SIGNED comparison, the sides are short)
// does not become a texture, and the texture that was in Index is not released. The sides go up to the next power of 2
// (at most 256); the TGA lines (bottom to top) are written top to bottom,
// BGRA -> RGBA, and the rest of the buffer is not zeroed (new, uninitialized).
//
// ORIGINAL BEHAVIOR, preserved: the same name cut up to the dot as LoadTextureJpg (with no
// dot in the name, the byte before the final 0 stays unwritten); the error message goes as a FORMAT to
// g_ErrorReport.Write; the return of fread is not tested; Ref goes up without checking whether the slot already had a
// texture. Different from LoadTextureJpg: the message is "%s - File not exist." (a single period,
// 0x00553094) and there is a glTexEnvf(GL_MODULATE) before the glTexParameteri.
bool LoadTextureTga(char* FileName, int Index, int Filter, int Wrap, char* ModelName, bool Check)
{
    char FileName2[256];
    char Text[256];         // in the original, the same space as NewFileName ([ESP+0x128])
    char NewFileName[256];

    if (UseDataOrData2Folder == 0)
    {
        strcpy(FileName2, "Data2\\");
        strcat(FileName2, FileName);
    }
    else
    {
        // strlen recomputed on every iteration, as in the binary.
        int i;
        for (i = 0; i < (int)strlen(FileName); i++)
        {
            NewFileName[i] = FileName[i];
            if (FileName[i] == '.')
            {
                break;
            }
        }
        NewFileName[i + 1] = NULL;

        strcpy(FileName2, "Data\\");
        strcat(FileName2, NewFileName);
        strcat(FileName2, "OZT");
    }

    FILE* fp = fopen(FileName2, "rb");
    if (fp == NULL)
    {
        if (Check)
        {
            if (ModelName == NULL)
            {
                sprintf(Text, "%s - File not exist.", FileName2);
            }
            else
            {
                sprintf(Text, "%s of %s - File not exist.", FileName2, ModelName);
            }
            g_ErrorReport.Write(Text);
            g_ErrorReport.Write("\r\n");
            MessageBox(g_hWnd, Text, NULL, MB_OK);
            SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        }
        return false;
    }

    fseek(fp, 0, SEEK_END);
    int Size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    // The original calls operator new (0x0053D1AE) and operator delete (0x0053D08C).
    BYTE* PakBuffer = new BYTE[Size];
    fread(PakBuffer, 1, Size, fp);
    fclose(fp);

    int PakIndex = 12;
    if (UseDataOrData2Folder == 0)
    {
        SaveImage(4, "OZT", FileName, PakBuffer, Size);
    }
    else
    {
        PakIndex = 16;
    }

    short nx = *((short*)(PakBuffer + PakIndex));
    PakIndex += 2;
    short ny = *((short*)(PakBuffer + PakIndex));
    PakIndex += 2;
    char Bit = *((char*)(PakBuffer + PakIndex));
    PakIndex += 2;      // depth and image descriptor

    if (Bit != 32 || nx > 256 || ny > 256)
    {
        delete[] PakBuffer;
        return false;
    }

    // Signed comparisons (JGE / JL), as in LoadTextureJpg.
    int Width;
    int Height;
    for (Width = 1; Width < nx && Width < 256; Width <<= 1);
    for (Height = 1; Height < ny && Height < 256; Height <<= 1);

    BITMAP_t* b = &Bitmaps[Index];
    ReleaseTexture(Index);

    b->Components = 4;
    b->Width = (float)Width;
    b->Height = (float)Height;
    // The size uses the literal 4 (`shl edx, 2` at 0x00524AE5), not Components. ReleaseTexture frees
    // with delete[].
    b->Buffer = new BYTE[Width * Height * 4];
    // DEVIATION OF LETTER in service of fidelity: same reason as LoadTextureJpg - the original does not
    // zero, and the remainder (image smaller than the rounded-up texture) shows what the heap had; zeroed
    // in VC6 release, 0xCD in the VS2022 Debug heap.
    memset(b->Buffer, 0, Width * Height * 4);
    TotalTextureMemory += b->Components * Height * Width;

    for (int y = 0; y < ny; y++)
    {
        BYTE* src = &PakBuffer[PakIndex];
        PakIndex += nx * 4;
        BYTE* dst = &b->Buffer[b->Components * (ny - 1 - y) * Width];

        for (int x = 0; x < nx; x++)
        {
            dst[0] = src[2];
            dst[1] = src[1];
            dst[2] = src[0];
            dst[3] = src[3];
            src += 4;
            dst += b->Components;
        }
    }

    delete[] PakBuffer;

    b->Ref++;
    glGenTextures(1, &b->TextureNumber);
    glBindTexture(GL_TEXTURE_2D, b->TextureNumber);
    glTexImage2D(GL_TEXTURE_2D, 0, 4, Width, Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, b->Buffer);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);   // 0x46040000 = 8448.0f
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, Filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, Filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, Wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, Wrap);

    return true;
}

// @ 0x00524C70 - releases one reference of texture Index; the last one deletes the OpenGL texture and
// the pixels, and subtracts the size from TotalTextureMemory. Slot without pixels or reference: nothing.
//
// The size is computed before the Ref test (as in the binary), with Height and Width truncated
// to int (__ftol) one at a time.
void ReleaseTexture(int Index)
{
    BITMAP_t* b = &Bitmaps[Index];
    if (b->Buffer == NULL)
    {
        return;
    }

    int Size = b->Components * (int)b->Height * (int)b->Width;

    if (b->Ref > 0)
    {
        b->Ref--;
        if (b->Ref == 0)
        {
            glDeleteTextures(1, &b->TextureNumber);
            b->FileName[0] = 0;
            // The original calls operator delete (0x0053D08C): it is the BYTE delete[] in VC6.
            delete[] b->Buffer;
            b->Buffer = NULL;
            TotalTextureMemory -= Size;
        }
    }
}
